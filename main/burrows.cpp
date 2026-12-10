// SPDX-License-Identifier: GPL-3.0-only
#include "burrows.hpp"
#include "console_theme.hpp"
#include "memory.hpp"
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
void draw(fabgl::Canvas& c,int selected,bool sd){
    c.setBrushColor(C::Cyan);c.clear();
    box(c,0,0,640,32,C::Blue,C::BrightWhite);text(c,12,8,"BURROWS  /  VEGA OS");
    box(c,12,52,616,330,C::Black,C::BrightWhite);text(c,24,62,"Applications");
    for(int i=0;i<count;++i){
        int x=28+(i%2)*302,y=92+(i/2)*88;
        box(c,x,y,282,72,i==selected?C::Blue:C::Black,i==selected?C::BrightYellow:C::BrightWhite);
        char number[4];snprintf(number,sizeof number,"%d",i+1);
        text(c,x+10,y+8,number,C::BrightYellow);text(c,x+36,y+8,apps[i].title);text(c,x+36,y+32,apps[i].detail);
    }
    auto heap=vega::memory_stats();char status[96];
    snprintf(status,sizeof status,"SD: %s   Internal: %u KiB   PSRAM: %u KiB",sd?"ready":"offline",unsigned(heap.internal_free/1024),unsigned(heap.external_free/1024));
    box(c,12,394,616,40,C::Black,C::BrightWhite);text(c,24,406,status);
    box(c,0,448,640,32,C::Blue,C::BrightWhite);text(c,12,456,"TAB / WASD select   ENTER launch   1-6 shortcut   ESC quit");
    c.waitCompletion(false);
}
}
const char* run_burrows(fabgl::VGA16Controller& display,fabgl::Terminal& term,bool sd){
    fabgl::Canvas c(&display);
    if(c.getWidth()<640||c.getHeight()<480){term.write("Burrows needs 640x480.\r\n");return nullptr;}
    term.enableCursor(false);vTaskDelay(pdMS_TO_TICKS(100));
    int selected=0;draw(c,selected,sd);const char* result=nullptr;
    for(;;){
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
        if(previous!=selected)draw(c,selected,sd);
    }
    c.waitCompletion(false);theme_clear(term);term.enableCursor(true);return result;
}
