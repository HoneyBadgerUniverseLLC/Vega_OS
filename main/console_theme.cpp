// SPDX-License-Identifier: GPL-3.0-only
#include "console_theme.hpp"
#include "theme_policy.hpp"
#include <cstring>
namespace {
using C=fabgl::Color;
struct Theme {const char* name; C fg,bg;};
constexpr Theme themes[]={{"CLASSIC",C::White,C::Black},{"SINCLAIR",C::Black,C::BrightWhite},{"GREEN",C::Green,C::Black},{"AMBER",C::BrightYellow,C::Black}};
uint8_t selected=vega::default_theme;
static_assert(sizeof themes/sizeof themes[0]==vega::theme_count);
}
void theme_load(){selected=vega::boot_theme();}
void theme_restore(fabgl::Terminal& t){
    // The graphics canvas shares the display controller's pen and brush.
    // Restore terminal-owned colors after any direct canvas drawing.
    t.setForegroundColor(themes[selected].fg,true);
    t.setBackgroundColor(themes[selected].bg,true);
    t.write("\x1b[0m");
    t.flush(false);
}
void theme_clear(fabgl::Terminal& t,bool show_cursor){
    t.enableCursor(false);
    t.write("\x1b[?5l\x1b[r");
    theme_restore(t);
    // All clear operations are queued in the terminal task, not a competing canvas.
    t.clear(true);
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
        selected=i;theme_clear(t);
        t.write("Theme changed for this session.\r\n");return true;
    }
    t.write("Unknown theme. Type THEME.\r\n");return true;
}
