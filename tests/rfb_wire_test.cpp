// SPDX-License-Identifier: GPL-3.0-only
#include "rfb_wire.hpp"
#include <cassert>
using namespace vega::rfb;
int main(){
 Format f;uint8_t out[4]{};f.pixel(out,255,0,0);assert(out[0]==224);f.pixel(out,255,255,255);assert(out[0]==255);
 uint8_t fmt[16]={32,24,0,1,0,255,0,255,0,255,16,8,0};assert(f.set(fmt));f.pixel(out,255,85,0);assert(out[0]==0&&out[1]==85&&out[2]==255&&out[3]==0);
 fmt[2]=1;assert(f.set(fmt));f.pixel(out,255,85,0);assert(out[0]==0&&out[1]==255&&out[2]==85&&out[3]==0);
 fmt[10]=32;assert(!f.set(fmt));fmt[10]=8;assert(!f.set(fmt));fmt[10]=16;fmt[5]=254;assert(!f.set(fmt));
 uint8_t req[10]={3,1,0,0,0,0,2,128,1,224};Rect r{};assert(rectangle(req,640,480,r));req[7]=129;assert(!rectangle(req,640,480,r));req[7]=0;req[6]=0;assert(!rectangle(req,640,480,r));
 uint8_t enc[4]={2,0,0,64};assert(message_size(enc,1)==0);assert(message_size(enc,4)==260);enc[3]=65;assert(message_size(enc,4)==-1);enc[0]=6;assert(message_size(enc,4)==-1);
}
