// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "video_profile.hpp"
#include "burrows_session.hpp"
// Returns the selected application or nullptr when leaving the desktop.
const vega::BurrowsApp* run_burrows(vega::Display&,fabgl::Terminal&,bool,int& selected);
