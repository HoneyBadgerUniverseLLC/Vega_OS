// SPDX-License-Identifier: GPL-3.0-only
#include "graphics_layout.hpp"
#include <cassert>
int main(){
    for(int w: {320,400,640,800,1024})for(int h: {232,240,300,350,400,480,600,768}){
        auto p=vega::paint_layout(w,h);
        assert(p.valid());
        assert(p.left+32*p.cell<=p.palette);
        assert(p.top+24*p.cell<=h);
        assert(p.palette+65<w);
        assert(p.top+176<h);
        auto d=vega::desktop_layout(w,h);
        assert(d.valid());
        assert(16+2*d.tile_width<=w);
        assert(34+2*(d.tile_height+4)+d.tile_height<=h-44);
    }
    assert(!vega::paint_layout(200,480).valid());
    assert(!vega::paint_layout(640,200).valid());
    assert(!vega::desktop_layout(640,100).valid());
}
