// SPDX-License-Identifier: GPL-3.0-only
#include "video_profile.hpp"
#include "remote.hpp"
#include "console_theme.hpp"
#include "tessera_app.hpp"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <cstdio>
#include <cstring>
#include <algorithm>

namespace {
class VegaPlatform final : public tessera::Platform {
    fabgl::Canvas cv;
    fabgl::Terminal& term;
    uint8_t prev[512]{};
    bool first=true;
    unsigned oldx=0,oldy=0;
    int scale=5;
    static constexpr int left=12,top=36;
    void text(int x,int y,const char* s) {cv.setPenColor(fabgl::Color::BrightWhite);cv.drawText(x,y,s);}
    void cell(unsigned x,unsigned y,bool alive) {
        cv.setBrushColor(alive?fabgl::Color::BrightGreen:fabgl::Color::Black);
        int xx=left+int(x)*scale,yy=top+int(y)*scale;
        cv.fillRectangle(xx,yy,xx+scale-1,yy+scale-1);
    }
public:
    VegaPlatform(vega::Display& d,fabgl::Terminal& t):cv(&d),term(t){}
    void begin() override {
        term.enableCursor(false);
        vTaskDelay(pdMS_TO_TICKS(100));
        scale=std::max(1,std::min(5,std::min((cv.getWidth()-200)/64,(cv.getHeight()-84)/64)));
        cv.setBrushColor(fabgl::Color::Black);cv.clear();
        text(left,8,"TESSERAGRID / VEGA");
        cv.setPenColor(fabgl::Color::BrightWhite);
        cv.drawRectangle(left-1,top-1,left+64*scale,top+64*scale);
        cv.waitCompletion(false);
    }
    void draw(const tessera::Frame& f) override {
        for(unsigned y=0;y<64;y++) {
            for(unsigned x=0;x<64;x++) {
                unsigned i=y*64+x;
                bool v=(f.cells[i>>3]>>(i&7))&1;
                bool old=(prev[i>>3]>>(i&7))&1;
                if(first||v!=old||(x==oldx&&y==oldy)||(x==f.x&&y==f.y)) cell(x,y,v);
            }
            cv.waitCompletion(false);
        }
        memcpy(prev,f.cells,sizeof(prev));first=false;oldx=f.x;oldy=f.y;
        cv.setPenColor(fabgl::Color::BrightYellow);
        int xx=left+int(f.x)*scale,yy=top+int(f.y)*scale;
        cv.drawRectangle(xx,yy,xx+scale-1,yy+scale-1);
        int sx=left+64*scale+14;
        cv.setBrushColor(fabgl::Color::Black);
        cv.fillRectangle(sx,top,cv.getWidth()-1,std::min(cv.getHeight()-1,top+205));
        char b[64];
        snprintf(b,sizeof(b),"GEN %lu",(unsigned long)f.generation);text(sx,top,b);
        snprintf(b,sizeof(b),"POP %lu",(unsigned long)f.population);text(sx,top+18,b);
        text(sx,top+36,f.rule==0?"LIFE":f.rule==1?"HIGHLIFE":"SEEDS");
        text(sx,top+54,f.running?"RUNNING":"PAUSED");
        text(sx,top+72,f.wrap?"WRAP":"EDGE");
        snprintf(b,sizeof(b),"SPEED %u",f.speed);text(sx,top+90,b);
        text(sx,top+114,"SPACE Run/Pause");text(sx,top+132,"N Step  R Random");
        text(sx,top+150,"C Clear M Rule");text(sx,top+168,f.repeat_enabled?"T Repeat ON":"T Repeat OFF");
        if(f.repeat_period) {
            snprintf(b,sizeof(b),"P%u (%+d,%+d)",f.repeat_period,f.repeat_dx,f.repeat_dy);
            text(sx,top+186,b);
        } else text(sx,top+186,"Q Exit");
        int y=top+64*scale+10;
        text(left,y,"WASD Move   E Edit   B Edge   +/- Speed   P Glider");
        cv.waitCompletion(false);
        remote_frame("LIFE",f.cells,512,f.x,f.y,(unsigned long)f.generation,(unsigned long)f.population);
    }
    int key() override { return remote_key(term); }
    uint32_t millis() override {return uint32_t(esp_timer_get_time()/1000);}
    void sleep(unsigned ms) override {vTaskDelay(pdMS_TO_TICKS(ms));}
    void end() override {
        cv.waitCompletion(false);
        theme_clear(term);
        term.enableCursor(true);
    }
};
}
void run_tesseragrid(vega::Display& display,fabgl::Terminal& term) {
    VegaPlatform p(display,term); tessera::run(p);
}
