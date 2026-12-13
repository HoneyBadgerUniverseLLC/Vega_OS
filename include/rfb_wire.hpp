// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>
#include <cstddef>
namespace vega::rfb {
inline uint16_t be16(const uint8_t* p){return uint16_t((uint16_t(p[0])<<8)|p[1]);}
inline void put16(uint8_t* p,uint16_t n){p[0]=uint8_t(n>>8);p[1]=uint8_t(n);}
struct Format {
    uint8_t bytes=1; bool big=false; uint16_t r=7,g=7,b=3; uint8_t rs=5,gs=2,bs=0;
    bool set(const uint8_t* p){
        if((p[0]!=8&&p[0]!=16&&p[0]!=32)||p[1]==0||p[1]>p[0]||p[2]>1||p[3]!=1)return false;
        Format f{uint8_t(p[0]/8),p[2]!=0,be16(p+4),be16(p+6),be16(p+8),p[10],p[11],p[12]};
        uint64_t used=0;unsigned bits=0;
        for(unsigned i=0;i<3;++i){const uint32_t m=i==0?f.r:i==1?f.g:f.b;const unsigned sh=i==0?f.rs:i==1?f.gs:f.bs;if(!m||(m&(m+1))||sh>=p[0])return false;uint64_t mask=uint64_t(m)<<sh;if(mask>=(uint64_t(1)<<p[0])||(used&mask))return false;used|=mask;for(uint32_t v=m;v;v>>=1)++bits;}
        if(bits>p[1])return false;
        *this=f;return true;
    }
    void pixel(uint8_t* p,uint8_t red,uint8_t green,uint8_t blue)const{
        uint32_t n=((uint32_t(red)*r+127)/255)<<rs | ((uint32_t(green)*g+127)/255)<<gs | ((uint32_t(blue)*b+127)/255)<<bs;
        for(unsigned i=0;i<bytes;++i)p[big?bytes-1-i:i]=uint8_t(n>>(8*i));
    }
};
struct Rect {uint16_t x,y,w,h;};
inline bool rectangle(const uint8_t* p,unsigned width,unsigned height,Rect& r){r={be16(p+2),be16(p+4),be16(p+6),be16(p+8)};return r.w&&r.h&&unsigned(r.x)+r.w<=width&&unsigned(r.y)+r.h<=height;}
// Zero means more bytes required; -1 means unsupported/oversized.
inline int message_size(const uint8_t* p,size_t n){if(!n)return 0;switch(p[0]){case 0:return 20;case 2:if(n<4)return 0;return be16(p+2)<=64?4+4*be16(p+2):-1;case 3:return 10;case 4:return 8;case 5:return 6;default:return -1;}}
}
