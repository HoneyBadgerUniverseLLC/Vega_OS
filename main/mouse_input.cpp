// SPDX-License-Identifier: GPL-3.0-only
#include "mouse_input.hpp"
namespace vega {
namespace { fabgl::Mouse* device=nullptr; }
void mouse_attach(fabgl::Mouse* mouse){device=mouse;}
bool mouse_ready(){return device&&device->isMouseAvailable();}
bool mouse_poll(Pointer& p){
    if(!mouse_ready())return false;
    fabgl::MouseDelta delta{};
    if(!device->getNextDelta(&delta,0))return false;
    p.update(delta.deltaX,-delta.deltaY,delta.buttons.left,delta.buttons.right,delta.buttons.middle);
    return true;
}
MouseSession::MouseSession(Display& d,int w,int h):display(d),active(mouse_ready()),pointer(w,h){
    if(active){
        device->emptyQueue();
        display.setMouseCursorPos(pointer.x,pointer.y);
        display.setMouseCursor(fabgl::CursorName::CursorPointerShadowed);
    }
}
MouseSession::~MouseSession(){if(active)display.setMouseCursor(nullptr);}
bool MouseSession::poll(){
    if(!active||!mouse_poll(pointer))return false;
    display.setMouseCursorPos(pointer.x,pointer.y);
    return true;
}
}
