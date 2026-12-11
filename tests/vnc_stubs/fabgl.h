#pragma once
#include <cstdint>
#define VGA_640x480_60Hz "stub"
namespace fabgl {
struct Rect {int X1,Y1,X2,Y2;Rect(int a,int b,int c,int d):X1(a),Y1(b),X2(c),Y2(d){}};
struct RGB888 {uint8_t R=0,G=0,B=0;};
struct VGA16Controller {
 int getViewPortWidth(){return 4;} int getViewPortHeight(){return 2;}
 void readScreen(Rect r,RGB888* p){for(int x=r.X1;x<=r.X2;++x)*p++={255,uint8_t(r.Y1*85),0};}
};
}
