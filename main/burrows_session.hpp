// SPDX-License-Identifier: GPL-3.0-only
#pragma once
namespace vega {
struct BurrowsApp {
    const char* title;
    const char* detail;
    const char* command;
    bool text_output;
};
inline constexpr BurrowsApp burrows_apps[]={
    {"TesseraGrid","Cellular automata","TESSERA",false},
    {"Paint","Pixel sketchpad","PAINT",false},
    {"Files","SD card directory","FILES",true},
    {"Resources","Memory and network","SYS",true},
    {"Calendar","Calendar view","CALENDAR 2026 12",true},
    {"Reversi","Two-player board game","REVERSI",false},
};
inline constexpr int burrows_count=sizeof burrows_apps/sizeof burrows_apps[0];

// One desktop session, one foreground application at a time. Keep selection
// across launches; only leaving the launcher itself returns to the shell.
template<class Pick,class Launch,class Wait>
void run_burrows_session(Pick pick,Launch launch,Wait wait_for_text){
    int selected=0;
    while(const auto* app=pick(selected)){
        launch(app->command);
        if(app->text_output)wait_for_text();
    }
}
}
