// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "video_profile.hpp"
#include "pointer.hpp"
namespace vega {
void mouse_attach(fabgl::Mouse* mouse);
bool mouse_ready();
bool mouse_poll(Pointer& p);
class MouseSession {
    Display& display;
    bool active;
public:
    Pointer pointer;
    MouseSession(Display& d,int w,int h);
    ~MouseSession();
    MouseSession(const MouseSession&)=delete;
    bool poll();
};
}
