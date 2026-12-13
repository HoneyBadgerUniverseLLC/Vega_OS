// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "video_profile.hpp"
// Returns a constant application command or nullptr on exit.
const char* run_burrows(vega::Display&,fabgl::Terminal&,bool);
