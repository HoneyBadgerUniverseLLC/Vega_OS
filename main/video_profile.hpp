// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "fabgl.h"

#ifndef VEGA_VIDEO_PROFILE
#define VEGA_VIDEO_PROFILE 0
#endif

namespace vega {
#if VEGA_VIDEO_PROFILE == 0
using Display = fabgl::VGA16Controller;
inline constexpr const char* video_name = "VGA Classic";
inline constexpr const char* video_timing = VGA_640x480_60Hz;
inline constexpr int video_colors = 16;
#elif VEGA_VIDEO_PROFILE == 1
class Display : public fabgl::VGA8Controller {
protected:
    void setupDefaultPalette() override {
        using fabgl::RGB888;
        const RGB888 colors[]={{0,0,0},{0,0,128},{0,128,0},{0,128,128},
                               {128,0,0},{170,170,170},{255,255,0},{255,255,255}};
        for(int i=0;i<8;++i)setPaletteItem(i,colors[i]);
    }
};
inline constexpr const char* video_name = "SVGA Productivity";
inline constexpr const char* video_timing = SVGA_800x600_56Hz;
inline constexpr int video_colors = 8;
#elif VEGA_VIDEO_PROFILE == 2
class Display : public fabgl::VGA4Controller {
protected:
    void setupDefaultPalette() override {
        using fabgl::RGB888;
        const RGB888 colors[]={{0,0,0},{0,0,128},{170,170,170},{255,255,255}};
        for(int i=0;i<4;++i)setPaletteItem(i,colors[i]);
    }
};
inline constexpr const char* video_name = "XGA Professional";
inline constexpr const char* video_timing = SVGA_1024x768_60Hz;
inline constexpr int video_colors = 4;
#elif VEGA_VIDEO_PROFILE == 3
using Display = fabgl::VGA2Controller;
inline constexpr const char* video_name = "XGA Monochrome";
inline constexpr const char* video_timing = SVGA_1024x768_60Hz;
inline constexpr int video_colors = 2;
#else
#error Invalid VEGA_VIDEO_PROFILE
#endif
}
