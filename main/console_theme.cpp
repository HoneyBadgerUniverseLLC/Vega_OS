// SPDX-License-Identifier: GPL-3.0-only
#include "console_theme.hpp"
#include "nvs.h"
#include "theme_policy.hpp"
#include <cstring>
namespace {
using C=fabgl::Color;
struct Theme {const char* name; C fg,bg;};
constexpr Theme themes[]={{"CLASSIC",C::White,C::Black},{"SINCLAIR",C::Black,C::BrightWhite},{"GREEN",C::Green,C::Black},{"AMBER",C::BrightYellow,C::Black}};
uint8_t selected=vega::default_theme;
static_assert(sizeof themes/sizeof themes[0]==vega::theme_count);
}
void theme_load(){
    selected=vega::default_theme;
    nvs_handle_t h;if(nvs_open("vega_ui",NVS_READONLY,&h)!=ESP_OK)return;
    uint8_t v=0;if(nvs_get_u8(h,"theme",&v)==ESP_OK)selected=vega::validated_theme(v);nvs_close(h);
}
void theme_clear(fabgl::Terminal& t,bool show_cursor){
    // Drain old drawing and reset video attributes before changing the palette.
    t.flush(false);
    t.enableCursor(false);
    t.write("\x1b[?5l\x1b[0m\x1b[r");
    t.flush(false);
    t.setForegroundColor(themes[selected].fg,true);
    t.setBackgroundColor(themes[selected].bg,true);
    t.flush(false);
    // Clear the glyph map first, then explicitly fill the entire bitmap.
    // The glyph erase alone does not necessarily repaint the canvas margins.
    t.clear(true);
    t.flush(false);
    if(auto* canvas=t.canvas()){
        canvas->setBrushColor(themes[selected].bg);
        canvas->clear();
        canvas->waitCompletion(false);
    }
    t.enableCursor(show_cursor);
    t.flush(false);
}
bool theme_command(const char* line,fabgl::Terminal& t){
    if(strcmp(line,"THEME")==0){
        t.write("THEME CLASSIC | SINCLAIR | GREEN | AMBER | DEFAULT\r\nCurrent: ");
        t.write(themes[selected].name);t.write("\r\n");return true;
    }
    if(strncmp(line,"THEME ",6)!=0)return false;
    for(uint8_t i=0;i<vega::theme_count;++i)if(strcmp(line+6,themes[i].name)==0||(i==vega::default_theme&&strcmp(line+6,"DEFAULT")==0)){
        selected=i;theme_clear(t);nvs_handle_t h;
        auto e=nvs_open("vega_ui",NVS_READWRITE,&h);
        if(e==ESP_OK){e=nvs_set_u8(h,"theme",selected);if(e==ESP_OK)e=nvs_commit(h);nvs_close(h);}
        t.write(e==ESP_OK?"Theme saved.\r\n":"Theme changed for this session only.\r\n");return true;
    }
    t.write("Unknown theme. Type THEME.\r\n");return true;
}
