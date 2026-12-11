// SPDX-License-Identifier: GPL-3.0-only
#include "burrows.hpp"
#include "console_theme.hpp"
#include "remote.hpp"
#include "memory.hpp"
#include "graphics_layout.hpp"
#include "mouse_input.hpp"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <cstdio>
namespace {
using C=fabgl::Color;
struct App{const char* title;const char* detail;const char* command;};
constexpr App apps[]={
    {"TesseraGrid","Cellular automata","TESSERA"},
    {"Paint","Pixel sketchpad","PAINT"},
    {"Files","SD card directory","FILES"},
    {"Resources","Memory and network","SYS"},
    {"Calendar","Calendar view","CALENDAR 2026 12"},
    {"Reversi","Two-player board game","REVERSI"},
};
constexpr int count=sizeof apps/sizeof apps[0];
void box(fabgl::Canvas& c,int x,int y,int w,int h,C fill,C edge){
    c.setBrushColor(fill);c.fillRectangle(x,y,x+w-1,y+h-1);
    c.setPenColor(edge);c.drawRectangle(x,y,x+w-1,y+h-1);
}
void text(fabgl::Canvas& c,int x,int y,const char* value,C color=C::BrightWhite){
    c.setPenColor(color);c.drawText(x,y,value);
}
void draw(fabgl::Canvas& c,const vega::DesktopLayout& l,int selected,bool sd){
    c.selectFont(&fabgl::FONT_8x16);
    c.setBrushColor(vega::video_colors>=8?C::Cyan:C::Black);c.clear();
    box(c,0,0,l.width,26,C::Blue,C::BrightWhite);text(c,8,5,"BURROWS / VEGA OS");
    for(int i=0;i<count;++i){
        int x=8+(i%2)*(l.tile_width+8),y=34+(i/2)*(l.tile_height+4);
        box(c,x,y,l.tile_width,l.tile_height,i==selected?C::Blue:(vega::video_colors==2?C::BrightWhite:C::White),i==selected?C::BrightWhite:C::Black);
        char number[4];snprintf(number,sizeof number,"%d",i+1);
        const auto fg=i==selected?C::BrightWhite:C::Black;
        text(c,x+6,y+5,number,fg);text(c,x+22,y+5,apps[i].title,fg);
        if(l.tile_height>=36&&l.tile_width>=216)text(c,x+8,y+21,apps[i].detail,fg);
    }
    auto heap=vega::memory_stats();char status[96];
    snprintf(status,sizeof status,"SD:%s  RAM:%uK  PSRAM:%uK",sd?"OK":"OFF",unsigned(heap.internal_free/1024),unsigned(heap.external_free/1024));
    box(c,0,l.height-46,l.width,22,vega::video_colors==2?C::BrightWhite:C::White,C::Black);
    text(c,8,l.height-43,status,C::Black);
    box(c,0,l.height-24,l.width,24,vega::video_colors==2?C::BrightWhite:C::White,C::Black);
    text(c,8,l.height-20,"TAB/WASD  ENTER  1-6  ESC",C::Black);
    c.waitCompletion(false);
}
}
const char* run_burrows(vega::Display& display,fabgl::Terminal& term,bool sd){
    fabgl::Canvas c(&display);
    const auto layout=vega::desktop_layout(c.getWidth(),c.getHeight());
    if(!layout.valid()){term.write("Burrows: drawable viewport too small.\r\n");return nullptr;}
    term.enableCursor(false);vTaskDelay(pdMS_TO_TICKS(100));
    int selected=0;draw(c,layout,selected,sd);const char* result=nullptr;
    { vega::MouseSession mouse(display,c.getWidth(),c.getHeight());
    for(;;){
        remote_poll();
        if(mouse.poll()){
            int tile=vega::tile_at(mouse.pointer.x,mouse.pointer.y,layout.tile_width,layout.tile_height);
            if(tile>=0){
                if(tile!=selected){selected=tile;draw(c,layout,selected,sd);}
                if(mouse.pointer.pressed){result=apps[tile].command;break;}
            }
        }
        if(!term.available()){vTaskDelay(pdMS_TO_TICKS(10));continue;}
        int k=term.read();if(k>='a'&&k<='z')k-=32;
        if(k==27||k=='Q')break;
        if(k==13||k==10){result=apps[selected].command;break;}
        if(k>='1'&&k<='0'+count){result=apps[k-'1'].command;break;}
        int previous=selected;
        if(k==9||k=='D')selected=(selected+1)%count;
        else if(k=='A')selected=(selected+count-1)%count;
        else if(k=='W')selected=(selected+count-2)%count;
        else if(k=='S')selected=(selected+2)%count;
        if(previous!=selected)draw(c,layout,selected,sd);
    }
    } // hide pointer before returning to the terminal
    c.waitCompletion(false);theme_clear(term);term.enableCursor(true);return result;
}
