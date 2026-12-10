// SPDX-License-Identifier: GPL-3.0-only
#include "reversi.hpp"
#include <cassert>
#include <cstdio>
int main(){
    vega::Reversi g;assert(g.count(1)==2&&g.count(2)==2&&g.turn()==1);
    assert(g.legal(3,2,1)&&!g.legal(0,0,1));assert(!g.move(0,0));
    assert(g.move(3,2)&&g.count(1)==4&&g.count(2)==1&&g.turn()==2);
    assert(!g.pass());
    unsigned moves=1,passes=0;
    while(!g.finished()){
        if(!g.has_move(g.turn())){assert(g.pass());++passes;continue;}
        bool moved=false;for(int y=0;y<8&&!moved;++y)for(int x=0;x<8&&!moved;++x)if(g.legal(x,y,g.turn())){assert(g.move(x,y));moved=true;++moves;}
        assert(moved&&moves<=60&&passes<=60&&g.count(1)+g.count(2)==moves+4);
    }
    assert(!g.pass());puts("Reversi checks passed");
}
