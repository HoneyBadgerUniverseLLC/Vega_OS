// SPDX-License-Identifier: GPL-3.0-only
#include "vnc_lab.hpp"
#include "rfb_wire.hpp"
#include "remote_tls.hpp"
#include "memory.hpp"
#include "esp_timer.h"
#include <cstring>
#include <new>
#include "esp_heap_caps.h"
namespace vega {
namespace {
Display* screen=nullptr;
// All RFB traffic runs inside the already authenticated TLS session.
// No separate network socket; one scanline at a time, no full-frame copy.
constexpr unsigned max_width=1024;
struct Session {
    rfb::Format fmt;rfb::Rect rect{};
    unsigned width=0,height=0,row=0,stage=0,used=0,remaining=0,offset=0;
    int64_t progress=0;
    uint8_t input[260]{},output[4096]{};
    fabgl::RGB888 pixels[max_width]{};
};
Session* s=nullptr;
void queue(const void* data,unsigned size){memcpy(s->output,data,size);s->remaining=size;s->offset=0;}
bool drain(){if(!s->remaining)return true;int n=tls_write(reinterpret_cast<const char*>(s->output+s->offset),s->remaining>1024?1024:s->remaining);if(n<0||unsigned(n)>s->remaining)return false;if(n){s->remaining-=unsigned(n);s->offset+=unsigned(n);s->progress=esp_timer_get_time();}return true;}
bool read_to(unsigned count){while(s->used<count){int n=tls_read(s->input+s->used,count-s->used);if(n<0)return false;if(n==0)return true;s->used+=unsigned(n);s->progress=esp_timer_get_time();}return true;}
}
void vnc_attach(Display& d){screen=&d;}
void vnc_stop(){if(s){s->~Session();heap_caps_free(s);}s=nullptr;}
bool vnc_start(){vnc_stop();if(!screen)return false;unsigned w=screen->getViewPortWidth(),h=screen->getViewPortHeight();if(!w||w>max_width||!h||h>1024)return false;void* mem=heap_caps_calloc(1,sizeof(Session),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);if(!mem)return false;s=new(mem) Session{};s->width=w;s->height=h;s->progress=esp_timer_get_time();queue("RFB 003.008\n",12);return true;}
bool vnc_poll(){
    if(!s||esp_timer_get_time()-s->progress>15000000)return false;
    if(s->remaining)return drain();
    if(s->stage==4&&s->row<s->rect.h){
        unsigned y=s->rect.y+s->row;screen->readScreen(fabgl::Rect(s->rect.x,y,s->rect.x+s->rect.w-1,y),s->pixels);
        for(unsigned x=0;x<s->rect.w;++x){const auto& p=s->pixels[x];s->fmt.pixel(s->output+x*s->fmt.bytes,p.R,p.G,p.B);}
        s->offset=0;s->remaining=s->rect.w*s->fmt.bytes;++s->row;return drain();
    }
    unsigned need=s->stage==0?12:s->stage==1||s->stage==2?1:0;
    if(s->stage==3){if(!read_to(1))return false;if(!s->used)return true;if(s->input[0]==2){if(!read_to(4))return false;if(s->used<4)return true;}int n=rfb::message_size(s->input,s->used);if(n<=0)return false;need=unsigned(n);}
    if(s->stage==4){s->stage=3;s->rect={};s->row=0;return true;}
    if(!read_to(need))return false;
    if(s->used<need)return true;
    auto* p=s->input;s->used=0;
    if(s->stage==0){if(memcmp(p,"RFB 003.008\n",12))return false;const uint8_t a[]={1,1};queue(a,2);s->stage=1;return true;}
    if(s->stage==1){if(p[0]!=1)return false;const uint8_t ok[4]={};queue(ok,4);s->stage=2;return true;}
    if(s->stage==2){const char name[]="Vega II - view only";uint8_t init[24+sizeof name-1]{};rfb::put16(init,s->width);rfb::put16(init+2,s->height);init[4]=8;init[5]=8;init[7]=1;init[9]=7;init[11]=7;init[13]=3;init[14]=5;init[15]=2;init[23]=sizeof name-1;memcpy(init+24,name,sizeof name-1);queue(init,sizeof init);s->stage=3;return true;}
    if(p[0]==0)return s->fmt.set(p+4);
    if(p[0]==2||p[0]==4||p[0]==5)return true; // raw only; ignore input in this milestone
    if(p[0]!=3||!rfb::rectangle(p,s->width,s->height,s->rect))return false;
    // Raw rectangle, including on incremental requests. No unbounded history.
    uint8_t h[16]{};h[3]=1;rfb::put16(h+4,s->rect.x);rfb::put16(h+6,s->rect.y);rfb::put16(h+8,s->rect.w);rfb::put16(h+10,s->rect.h);queue(h,sizeof h);s->row=0;s->stage=4;return true;
}
}
