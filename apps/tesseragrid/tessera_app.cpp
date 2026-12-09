// SPDX-License-Identifier: MIT
#include "tessera_app.hpp"
#include "engine.h"
#include <cstdio>
#include <cstring>

namespace tessera {
void run(Platform& p) {
    tg_grid grid{};
    unsigned x=32,y=32,rule=0,speed=4;
    bool running=true,dirty=true;
    uint32_t seed=p.millis(),last=seed;
    tg_rule(&grid,rule); grid.wrap=1; tg_random(&grid,seed);
    p.begin();
    while(true) {
        int k=p.key();
        if(k=='q'||k=='Q'||k==27) break;
        if(k>='A'&&k<='Z') k+=32;
        if(k>=0) dirty=true;
        switch(k) {
        case ' ': running=!running; break;
        case 'n': running=false; tg_step(&grid); break;
        case 'r': tg_random(&grid,++seed); break;
        case 'c': running=false; tg_clear(&grid); break;
        case 'm': rule=(rule+1)%3; tg_rule(&grid,rule); break;
        case 'b': grid.wrap^=1; break;
        case 'w': y=(y+63)&63; break;
        case 's': y=(y+1)&63; break;
        case 'a': x=(x+63)&63; break;
        case 'd': x=(x+1)&63; break;
        case 'e': case 13: running=false; tg_set(&grid,x,y,!tg_get(&grid,x,y)); break;
        case '+': case '=': if(speed<8) ++speed; break;
        case '-': if(speed>1) --speed; break;
        case 'p': running=false; tg_clear(&grid); tg_set(&grid,32,31,1); tg_set(&grid,33,32,1); tg_set(&grid,31,33,1); tg_set(&grid,32,33,1); tg_set(&grid,33,33,1); break;
        default: break;
        }
        uint32_t now=p.millis();
        if(running && now-last >= (9-speed)*40) {tg_step(&grid); last=now; dirty=true;}
        if(dirty) {
            Frame f{grid.cells,grid.generation,grid.population,x,y,rule,speed,running,grid.wrap!=0};
            p.draw(f); dirty=false;
        }
        p.sleep(15);
    }
    p.end();
}
}
