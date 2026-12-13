// SPDX-License-Identifier: GPL-3.0-only
#include "pointer.hpp"
#include <cassert>
int main(){
    vega::Pointer p(640,350);
    p.update(1000,-1000,true,false,false);
    assert(p.x==639&&p.y==0&&p.pressed);
    p.update(-1000,1000,true,false,false);
    assert(p.x==0&&p.y==349&&!p.pressed);
    p.update(0,0,false,false,false);
    p.update(0,0,true,false,false);
    assert(p.pressed);
    assert(vega::tile_at(8,34,100,40)==0);
    assert(vega::tile_at(108,34,100,40)==-1);
    assert(vega::tile_at(116,34,100,40)==1);
    assert(vega::tile_at(116,122,100,40)==5);
    assert(vega::tile_at(8,166,100,40)==-1);
}
