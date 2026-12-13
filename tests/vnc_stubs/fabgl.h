#pragma once
#include <cstdint>
#define VGA_640x480_60Hz "stub"
namespace fabgl {
struct Rect {int X1,Y1,X2,Y2;Rect(int a,int b,int c,int d):X1(a),Y1(b),X2(c),Y2(d){}};
struct RGB888 {uint8_t R=0,G=0,B=0;};
struct VGA16Controller {
 bool changed=false;unsigned reads=0;
 int getViewPortWidth(){return 4;} int getViewPortHeight(){return 2;}
 void readScreen(Rect r,RGB888* p){++reads;for(int x=r.X1;x<=r.X2;++x)*p++=changed&&x==2&&r.Y1==1?RGB888{0,255,0}:RGB888{255,uint8_t(r.Y1*85),0};}
};
}
