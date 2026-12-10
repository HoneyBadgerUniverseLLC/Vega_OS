// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "fabgl.h"
// Returns a constant application command or nullptr on exit.
const char* run_burrows(fabgl::VGA16Controller&,fabgl::Terminal&,bool);
