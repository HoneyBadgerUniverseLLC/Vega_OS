// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>
using VegaOutput=void(*)(const char*);
void wifi_scan(VegaOutput);
void wifi_status(VegaOutput);
void wifi_off(VegaOutput);
void wifi_connect(VegaOutput,const char*,const char*,bool);

void wifi_boot();
void wifi_on(VegaOutput);
void wifi_forget(VegaOutput);
void wifi_poll();

bool wifi_remote_address(uint32_t& ip,uint32_t& mask,uint8_t* ssid=nullptr);
