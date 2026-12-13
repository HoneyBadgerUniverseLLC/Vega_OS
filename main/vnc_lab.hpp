// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "video_profile.hpp"
namespace vega {void vnc_attach(Display&); bool vnc_start(); bool vnc_poll(); void vnc_stop();}
