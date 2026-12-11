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
        auto r=vega::reversi_layout(w,h);
        assert(r.valid());
        assert(r.left+8*r.cell<r.panel);
        assert(r.top+8*r.cell<=h);
        assert(r.panel+13*8<=w);
        assert(206+16<=h);
        for(int y=0;y<8;++y)for(int x=0;x<8;++x)
            assert(r.square_at(r.left+x*r.cell+r.cell/2,r.top+y*r.cell+r.cell/2)==y*8+x);
        assert(r.square_at(r.left-1,r.top)==-1);
        assert(r.square_at(r.left+8*r.cell,r.top)==-1);
        assert(r.square_at(r.left,r.top+8*r.cell)==-1);
        assert(r.square_at(r.panel,28)==-1);
        auto d=vega::desktop_layout(w,h);
        assert(d.valid());
        assert(16+2*d.tile_width<=w);
        assert(34+2*(d.tile_height+4)+d.tile_height<=h-44);
    }
    assert(!vega::reversi_layout(319,480).valid());
    assert(!vega::reversi_layout(640,231).valid());
    assert(!vega::paint_layout(200,480).valid());
    assert(!vega::paint_layout(640,200).valid());
    assert(!vega::desktop_layout(640,100).valid());
}
