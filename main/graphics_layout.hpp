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
    return {w,h,(w-24)/2,(h-94)/3};
}
}
