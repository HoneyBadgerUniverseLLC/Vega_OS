// SPDX-License-Identifier: GPL-3.0-only
#include "vnc_lab.hpp"
#include "rfb_wire.hpp"
#include "remote_tls.hpp"
#include "memory.hpp"
#include "esp_timer.h"
#include <cstring>
#include <new>
#include <algorithm>
#include "esp_heap_caps.h"
namespace vega {
namespace {
Display* screen=nullptr;
// All RFB traffic runs inside the already authenticated TLS session.
// No separate network socket. Scan and send in bounded time slices.
// FabGL readScreen expands its RGB222 palette to exact multiples of 85.
// Keep one byte per pixel (0..63), 255 means not sent to this viewer.
constexpr unsigned max_width=1024;
constexpr int64_t scan_interval=10000, write_interval=10000, refresh_interval=500000;
constexpr unsigned rows_per_slice=4, wire_chunk=512;
struct Session {
    rfb::Format fmt;rfb::Rect rect{};
    unsigned width=0,height=0,row=0,stage=0,used=0,remaining=0,offset=0;
    int64_t progress=0,next_scan=0,next_write=0,next_refresh=0;
    rfb::Rect request{};
    unsigned scan_row=0,min_x=0,min_y=0,max_x=0,max_y=0;
    bool incremental=false,changed=false;
    uint8_t* cache=nullptr;
    uint8_t input[260]{},output[4096]{};
    fabgl::RGB888 pixels[max_width]{};
};
Session* s=nullptr;
void queue(const void* data,unsigned size){memcpy(s->output,data,size);s->remaining=size;s->offset=0;}
bool drain(){
    if(!s->remaining)return true;
    auto now=esp_timer_get_time();if(now<s->next_write)return true;
    s->next_write=now+write_interval;
    const auto count=std::min(s->remaining,wire_chunk);
    int n=tls_write(reinterpret_cast<const char*>(s->output+s->offset),count);
    if(n<0||unsigned(n)>count)return false;
    if(n){s->remaining-=unsigned(n);s->offset+=unsigned(n);s->progress=now;}
    return true;
}
uint8_t pack(const fabgl::RGB888& p){return uint8_t((p.R/85)<<4 | (p.G/85)<<2 | (p.B/85));}
void scan_line(unsigned y){
    const auto& r=s->request;
    screen->readScreen(fabgl::Rect(r.x,y,r.x+r.w-1,y),s->pixels);
    auto* cache=s->cache+y*s->width+r.x;
    for(unsigned x=0;x<r.w;++x){
        uint8_t v=pack(s->pixels[x]);
        if(!s->incremental||cache[x]!=v){
            unsigned absolute=r.x+x;
            s->min_x=std::min(s->min_x,absolute);s->max_x=std::max(s->max_x,absolute);
            s->min_y=std::min(s->min_y,y);s->max_y=std::max(s->max_y,y);s->changed=true;
        }
        cache[x]=v;
    }
}
void finish_scan(){
    if(!s->changed){const uint8_t empty[4]={};queue(empty,4);s->stage=3;s->next_refresh=esp_timer_get_time()+refresh_interval;return;}
    s->rect={uint16_t(s->min_x),uint16_t(s->min_y),uint16_t(s->max_x-s->min_x+1),uint16_t(s->max_y-s->min_y+1)};
    uint8_t h[16]{};h[3]=1;rfb::put16(h+4,s->rect.x);rfb::put16(h+6,s->rect.y);rfb::put16(h+8,s->rect.w);rfb::put16(h+10,s->rect.h);
    queue(h,sizeof h);s->row=0;s->stage=4;
}
bool read_to(unsigned count){while(s->used<count){int n=tls_read(s->input+s->used,count-s->used);if(n<0)return false;if(n==0)return true;s->used+=unsigned(n);s->progress=esp_timer_get_time();}return true;}
}
void vnc_attach(Display& d){screen=&d;}
void vnc_stop(){if(s){if(s->cache)heap_caps_free(s->cache);s->~Session();heap_caps_free(s);}s=nullptr;}
bool vnc_start(){vnc_stop();if(!screen)return false;unsigned w=screen->getViewPortWidth(),h=screen->getViewPortHeight();if(!w||w>max_width||!h||h>1024)return false;void* mem=heap_caps_calloc(1,sizeof(Session),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);if(!mem)return false;s=new(mem) Session{};s->width=w;s->height=h;s->cache=static_cast<uint8_t*>(heap_caps_calloc(w,h,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));if(!s->cache){vnc_stop();return false;}memset(s->cache,255,w*h);s->progress=esp_timer_get_time();queue("RFB 003.008\n",12);return true;}
bool vnc_poll(){
    if(!s||esp_timer_get_time()-s->progress>15000000)return false;
    if(s->remaining)return drain();
    if(s->stage==5){
        auto now=esp_timer_get_time();if(now<s->next_scan||now<s->next_refresh)return true;
        s->next_scan=now+scan_interval;
        for(unsigned i=0;i<rows_per_slice&&s->scan_row<s->request.h;++i,++s->scan_row)scan_line(s->request.y+s->scan_row);
        s->progress=now;
        if(s->scan_row==s->request.h)finish_scan();
        return true;
    }
    if(s->stage==4&&s->row<s->rect.h){
        if(esp_timer_get_time()<s->next_write)return true;
        const auto* cache=s->cache+(s->rect.y+s->row)*s->width+s->rect.x;
        for(unsigned x=0;x<s->rect.w;++x){uint8_t p=cache[x];s->fmt.pixel(s->output+x*s->fmt.bytes,((p>>4)&3)*85,((p>>2)&3)*85,(p&3)*85);}
        s->offset=0;s->remaining=s->rect.w*s->fmt.bytes;++s->row;return drain();
    }
    unsigned need=s->stage==0?12:s->stage==1||s->stage==2?1:0;
    if(s->stage==3){if(!read_to(1))return false;if(!s->used)return true;if(s->input[0]==2){if(!read_to(4))return false;if(s->used<4)return true;}int n=rfb::message_size(s->input,s->used);if(n<=0)return false;need=unsigned(n);}
    if(s->stage==4){s->stage=3;s->rect={};s->row=0;s->next_refresh=esp_timer_get_time()+refresh_interval;return true;}
    if(!read_to(need))return false;
    if(s->used<need)return true;
    auto* p=s->input;s->used=0;
    if(s->stage==0){if(memcmp(p,"RFB 003.008\n",12))return false;const uint8_t a[]={1,1};queue(a,2);s->stage=1;return true;}
    if(s->stage==1){if(p[0]!=1)return false;const uint8_t ok[4]={};queue(ok,4);s->stage=2;return true;}
    if(s->stage==2){const char name[]="Vega II - view only";uint8_t init[24+sizeof name-1]{};rfb::put16(init,s->width);rfb::put16(init+2,s->height);init[4]=8;init[5]=8;init[7]=1;init[9]=7;init[11]=7;init[13]=3;init[14]=5;init[15]=2;init[23]=sizeof name-1;memcpy(init+24,name,sizeof name-1);queue(init,sizeof init);s->stage=3;return true;}
    if(p[0]==0){if(!s->fmt.set(p+4))return false;memset(s->cache,255,s->width*s->height);return true;}
    if(p[0]==2||p[0]==4||p[0]==5)return true; // raw only; ignore input in this milestone
    if(p[0]!=3||!rfb::rectangle(p,s->width,s->height,s->request))return false;
    s->incremental=p[1]!=0;s->scan_row=0;s->changed=false;
    s->min_x=s->width;s->min_y=s->height;s->max_x=s->max_y=0;s->stage=5;
    return true;
}
}
