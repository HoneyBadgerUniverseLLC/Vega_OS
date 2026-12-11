// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algorithm>
namespace vega {
struct Pointer {
    int x,y,width,height;
    bool left=false,right=false,middle=false,pressed=false;
    Pointer(int w,int h):x(w/2),y(h/2),width(w),height(h){}
    void update(int dx,int dy,bool l,bool r,bool m){
        x=std::clamp(x+dx,0,width-1);
        y=std::clamp(y+dy,0,height-1);
        pressed=l&&!left; left=l; right=r; middle=m;
    }
};
inline int tile_at(int x,int y,int w,int h){
    if(x<8||y<34)return -1;
    int col=(x-8)/(w+8),row=(y-34)/(h+4);
    if(col>=2||row>=3||(x-8)%(w+8)>=w||(y-34)%(h+4)>=h)return -1;
    return row*2+col;
}
}
