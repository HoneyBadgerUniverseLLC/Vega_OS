// SPDX-License-Identifier: GPL-3.0-only
#include "video_profile.hpp"
#include "reversi.hpp"
#include "console_theme.hpp"
#include "remote.hpp"
#include "graphics_layout.hpp"
#include "mouse_input.hpp"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <cstdio>
namespace {
using C=fabgl::Color;
void label(fabgl::Canvas& c,int x,int y,const char* s){c.setPenColor(C::BrightWhite);c.drawText(x,y,s);}
void render(fabgl::Canvas& c,const vega::ReversiLayout& l,const vega::Reversi& game,int sx,int sy,const char* notice){
    c.setBrushColor(C::Black);c.clear();
    c.selectFont(&fabgl::FONT_8x16);
    label(c,8,4,"VEGA REVERSI / TWO PLAYERS");
    int S=l.cell,inset=S/5,mid=S/2,dot=std::max(1,S/16);
    for(int y=0;y<8;++y)for(int x=0;x<8;++x){
        int px=l.left+x*S,py=l.top+y*S;
        c.setBrushColor(C::Green);c.fillRectangle(px,py,px+S-2,py+S-2);
        auto color=game.at(x,y);
        if(color){c.setBrushColor(color==1?C::Black:C::BrightWhite);c.fillRectangle(px+inset,py+inset,px+S-2-inset,py+S-2-inset);}
        else if(game.legal(x,y,game.turn())){c.setBrushColor(C::BrightYellow);c.fillRectangle(px+mid-dot,py+mid-dot,px+mid+dot,py+mid+dot);}
        if(x==sx&&y==sy){c.setPenColor(C::BrightYellow);c.drawRectangle(px,py,px+S-2,py+S-2);}
    }
    char b[32];
    snprintf(b,sizeof b,"Black: %u",game.count(1));label(c,l.panel,28,b);
    snprintf(b,sizeof b,"White: %u",game.count(2));label(c,l.panel,46,b);
    if(game.finished())label(c,l.panel,68,game.count(1)==game.count(2)?"Draw":game.count(1)>game.count(2)?"Black wins":"White wins");
    else label(c,l.panel,68,game.turn()==1?"Black to move":"White to move");
    label(c,l.panel,94,"WASD: move");label(c,l.panel,112,"SPACE: place");label(c,l.panel,130,"Click: place");
    label(c,l.panel,148,"P: pass");label(c,l.panel,166,"R: restart");label(c,l.panel,184,"Q: exit");
    label(c,l.panel,206,notice);
    c.waitCompletion(false);
}
}
void run_reversi(vega::Display& display,fabgl::Terminal& term){
    fabgl::Canvas c(&display);
    const auto l=vega::reversi_layout(c.getWidth(),c.getHeight());
    if(!l.valid()){term.write("Reversi: drawable viewport too small (minimum 320x232).\r\n");return;}
    term.enableCursor(false);vTaskDelay(pdMS_TO_TICKS(100));vega::Reversi game;int x=3,y=2;render(c,l,game,x,y,"");
    {vega::MouseSession mouse(display,c.getWidth(),c.getHeight());
    for(;;){
        remote_poll();
        const char* notice="";
        if(mouse.poll()&&mouse.pointer.pressed){
            int square=l.square_at(mouse.pointer.x,mouse.pointer.y);
            if(square>=0){x=square%8;y=square/8;if(!game.move(x,y))notice="Illegal move";render(c,l,game,x,y,notice);}
        }
        if(!term.available()){vTaskDelay(pdMS_TO_TICKS(10));continue;}
        int key=term.read();if(key>='a'&&key<='z')key-=32;
        if(key=='Q'||key==27)break;
        notice="";
        switch(key){
            case 'W':y=(y+7)%8;break;case 'S':y=(y+1)%8;break;
            case 'A':x=(x+7)%8;break;case 'D':x=(x+1)%8;break;
            case ' ':if(!game.move(x,y))notice="Illegal move";break;
            case 'P':if(!game.pass())notice="Cannot pass";break;
            case 'R':game=vega::Reversi();x=3;y=2;break;
            default:continue;
        }
        render(c,l,game,x,y,notice);
    }}
    c.waitCompletion(false);theme_clear(term);term.enableCursor(true);
}
