// SPDX-License-Identifier: GPL-3.0-only
#include "video_profile.hpp"
#include "remote.hpp"
#include "console_theme.hpp"
#include "memory.hpp"
#include "graphics_layout.hpp"
#include "mouse_input.hpp"
#include <cstdio>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <algorithm>
#include <cstdint>
namespace {
constexpr int W=32,H=24;
using C=fabgl::Color;
// Keep original remote-frame ink IDs 0-7 stable.
const C colors[]={C::Black,C::Blue,C::Green,C::Cyan,C::Red,C::Magenta,C::BrightYellow,C::BrightWhite,
                  C::Yellow,C::White,C::BrightBlack,C::BrightRed,C::BrightGreen,C::BrightBlue,C::BrightMagenta,C::BrightCyan};
constexpr int ink_count=16;
void cell(fabgl::Canvas& c,const vega::PaintLayout& layout,int x,int y,uint8_t col,bool cursor){
    int S=layout.cell,px=layout.left+x*S,py=layout.top+y*S;
    c.setBrushColor(colors[col]);c.fillRectangle(px,py,px+S-1,py+S-1);
    if(cursor){c.setPenColor(col==6||col==7||col==9||col==12||col==15?C::Black:C::BrightWhite);c.drawRectangle(px,py,px+S-1,py+S-1);}
}
}
void run_paint(vega::Display& display,fabgl::Terminal& term){
    fabgl::Canvas c(&display);
    const auto layout=vega::paint_layout(c.getWidth(),c.getHeight());
    if(!layout.valid()){term.write("Paint: drawable viewport too small.\r\n");return;}
    vega::AppBuffer storage(W*H);
    if(!storage){term.write("Paint: PSRAM unavailable.\r\n");return;}
    auto* pixels=static_cast<uint8_t*>(storage.data());
    term.enableCursor(false);vTaskDelay(pdMS_TO_TICKS(100));
    int x=0,y=0;uint8_t ink=2;
    c.selectFont(&fabgl::FONT_8x16);
    c.setBrushColor(C::Black);c.clear();
    c.setPenColor(C::BrightWhite);c.drawText(8,4,"VEGA PAINT / RAM SKETCHPAD");
    c.drawText(8,20,"WASD move | SPACE draw | Q exit");
    c.drawText(8,36,"0-9 / [ ] ink | C clear");
    for(int i=0;i<ink_count;++i){
        int px=layout.palette+(i/8)*32,py=layout.top+(i%8)*18;
        c.setBrushColor(colors[i]);c.fillRectangle(px,py,px+14,py+13);
        c.setPenColor(C::BrightWhite);c.drawRectangle(px,py,px+14,py+13);
        char b[2]={"0123456789ABCDEF"[i],0};c.drawText(px+17,py,b);
    }
    cell(c,layout,x,y,pixels[0],true);c.waitCompletion(false);
    { vega::MouseSession mouse(display,c.getWidth(),c.getHeight());
    for(;;){
        remote_frame("PAINT",pixels,W*H,unsigned(x),unsigned(y));
        if(mouse.poll()){
            const auto& p=mouse.pointer;
            int gx=p.x-layout.left,gy=p.y-layout.top;
            if(gx>=0&&gy>=0&&gx<W*layout.cell&&gy<H*layout.cell){
                int ox=x,oy=y;x=gx/layout.cell;y=gy/layout.cell;
                if(p.left)pixels[y*W+x]=ink;
                cell(c,layout,ox,oy,pixels[oy*W+ox],false);
                cell(c,layout,x,y,pixels[y*W+x],true);
            }else if(p.pressed){
                int px=p.x-layout.palette,py=p.y-layout.top;
                if(px>=0&&px<64&&py>=0&&py<144&&px%32<15&&py%18<14)
                    ink=uint8_t((px/32)*8+py/18);
            }
            c.waitCompletion(false);
        }
        int k=remote_key(term);if(k<0){vTaskDelay(pdMS_TO_TICKS(10));continue;}
        if(k>='a'&&k<='z')k-=32;
        if(k=='Q'||k==27)break;
        int oldx=x,oldy=y;
        switch(k){
            case 'W':y=std::max(0,y-1);break;
            case 'S':y=std::min(H-1,y+1);break;
            case 'A':x=std::max(0,x-1);break;
            case 'D':x=std::min(W-1,x+1);break;
            case ' ':pixels[y*W+x]=ink;break;
            case '[':ink=uint8_t((ink+ink_count-1)%ink_count);break;
            case ']':ink=uint8_t((ink+1)%ink_count);break;
            case 'C':
                std::fill_n(pixels,W*H,0);
                c.setBrushColor(C::Black);c.fillRectangle(layout.left,layout.top,layout.left+W*layout.cell-1,layout.top+H*layout.cell-1);break;
            default:if(k>='0'&&k<='9')ink=uint8_t(k-'0');break;
        }
        cell(c,layout,oldx,oldy,pixels[oldy*W+oldx],false);
        cell(c,layout,x,y,pixels[y*W+x],true);
        c.setBrushColor(C::Black);c.fillRectangle(layout.palette,layout.top+148,layout.palette+65,layout.top+176);
        c.setPenColor(C::BrightWhite);c.drawText(layout.palette,layout.top+148,"Ink:");
        c.setBrushColor(colors[ink]);c.fillRectangle(layout.palette+36,layout.top+148,layout.palette+56,layout.top+163);
        c.waitCompletion(false);
    }
    } // hide pointer before returning to the terminal
    c.waitCompletion(false);theme_clear(term);term.enableCursor(true);
}
