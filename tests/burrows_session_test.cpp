// SPDX-License-Identifier: GPL-3.0-only
#include "burrows_session.hpp"
#include <cassert>
#include <cstring>
int main(){
    int picks=0, launches=0, pauses=0;
    vega::run_burrows_session([&](int& selected)->const vega::BurrowsApp* {
        assert(selected==(picks?((picks-1)%vega::burrows_count):0));
        if(picks==120)return nullptr;
        selected=picks++%vega::burrows_count;
        return &vega::burrows_apps[selected];
    },[&](const char* cmd){
        assert(!strcmp(cmd,vega::burrows_apps[launches%vega::burrows_count].command));
        ++launches;
    },[&]{
        int index=(launches-1)%vega::burrows_count;
        assert(index==2||index==3||index==4);
        ++pauses;
    });
    assert(picks==120&&launches==120&&pauses==60);
    // Esc at the launcher must not launch or pause.
    vega::run_burrows_session([](int&)->const vega::BurrowsApp*{return nullptr;},
        [](const char*){assert(false);},[]{assert(false);});
}
