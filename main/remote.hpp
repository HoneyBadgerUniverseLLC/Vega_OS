// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "fabgl.h"
#include "network.hpp"
bool remote_command(const char*,VegaOutput);
bool remote_take_command(char*,unsigned);
void remote_begin(bool remote=true);
void remote_finish();
void remote_poll();
void remote_boot();
void remote_storage_ready(bool);
bool remote_transfer_busy();
void remote_emit(const char*);
void remote_emit_char(char);
int remote_key(fabgl::Terminal&); // -1 when neither keyboard has input

void remote_frame(const char* kind,const unsigned char* data,unsigned bytes,unsigned x,unsigned y,unsigned long generation=0,unsigned long population=0);
