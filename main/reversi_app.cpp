// SPDX-License-Identifier: GPL-3.0-only
#include "video_profile.hpp"
#include "reversi.hpp"
#include "console_theme.hpp"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <cstdio>
namespace {
using C=fabgl::Color;
void label(fabgl::Canvas& c,int x,int y,const char* s){c.setPenColor(C::BrightWhite);c.drawText(x,y,s);}
void render(fabgl::Canvas& c,const vega::Reversi& game,int sx,int sy,const char* notice){
    c.setBrushColor(C::Black);c.clear();
    label(c,16,12,"VEGA REVERSI / TWO PLAYERS");
    for(int y=0;y<8;++y)for(int x=0;x<8;++x){
        int px=16+x*48,py=46+y*48;
        c.setBrushColor(C::Green);c.fillRectangle(px,py,px+46,py+46);
        auto color=game.at(x,y);
        if(color){c.setBrushColor(color==1?C::Black:C::BrightWhite);c.fillRectangle(px+10,py+10,px+36,py+36);}
        else if(game.legal(x,y,game.turn())){c.setBrushColor(C::BrightYellow);c.fillRectangle(px+21,py+21,px+25,py+25);}
        if(x==sx&&y==sy){c.setPenColor(C::BrightYellow);c.drawRectangle(px,py,px+46,py+46);}
    }
    char b[64];snprintf(b,sizeof b,"Black %u   White %u",game.count(1),game.count(2));label(c,416,58,b);
    if(game.finished())label(c,416,92,game.count(1)==game.count(2)?"Draw":game.count(1)>game.count(2)?"Black wins":"White wins");
    else label(c,416,92,game.turn()==1?"Black to move":"White to move");
    label(c,416,140,"WASD: move");label(c,416,166,"SPACE: place");label(c,416,192,"P: pass if blocked");label(c,416,218,"R: restart");label(c,416,244,"Q: exit");
    label(c,416,290,notice);
    c.waitCompletion(false);
}
}
void run_reversi(vega::Display& display,fabgl::Terminal& term){
    fabgl::Canvas c(&display);if(c.getWidth()<640||c.getHeight()<480){term.write("Reversi needs 640x480.\r\n");return;}
    term.enableCursor(false);vTaskDelay(pdMS_TO_TICKS(100));vega::Reversi game;int x=3,y=2;render(c,game,x,y,"");
    for(;;){
        if(!term.available()){vTaskDelay(pdMS_TO_TICKS(10));continue;}
        int key=term.read();if(key>='a'&&key<='z')key-=32;
        if(key=='Q'||key==27)break;
        const char* notice="";
        switch(key){
            case 'W':y=(y+7)%8;break;case 'S':y=(y+1)%8;break;
            case 'A':x=(x+7)%8;break;case 'D':x=(x+1)%8;break;
            case ' ':if(!game.move(x,y))notice="Illegal move";break;
            case 'P':if(!game.pass())notice="Pass not allowed";break;
            case 'R':game=vega::Reversi();x=3;y=2;break;
            default:continue;
        }
        render(c,game,x,y,notice);
    }
    c.waitCompletion(false);theme_clear(term);term.enableCursor(true);
}
