// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "fabgl.h"
void theme_load();
void theme_restore(fabgl::Terminal&);
void theme_clear(fabgl::Terminal&,bool show_cursor=true);
bool theme_command(const char*,fabgl::Terminal&);
