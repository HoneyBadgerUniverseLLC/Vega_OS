// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algorithm>
namespace vega {
struct PaintLayout {
    int left,top,cell,palette;
    bool valid() const { return cell>=2; }
};
inline PaintLayout paint_layout(int w,int h) {
    if(w<320||h<232)return {0,0,0,0};
    int cell=std::min((w-88)/32,(h-60)/24);
    return {8,52,cell,16+32*cell};
}
struct DesktopLayout {
    int width,height,tile_width,tile_height;
    bool valid() const {return width>=320&&height>=180&&tile_height>=20;}
};
inline DesktopLayout desktop_layout(int w,int h) {
    return {w,h,(w-24)/2,(h-96)/3};
}
struct ReversiLayout {
    int left,top,cell,panel;
    bool valid() const {return cell>=16;}
    int square_at(int x,int y) const {
        if(!valid()||x<left||y<top||x>=left+8*cell||y>=top+8*cell)return -1;
        return ((y-top)/cell)*8+(x-left)/cell;
    }
};
inline ReversiLayout reversi_layout(int w,int h) {
    if(w<320||h<232)return {0,0,0,0};
    int cell=std::min({(w-144)/8,(h-36)/8,64});
    return {8,28,cell,16+8*cell};
}
}
