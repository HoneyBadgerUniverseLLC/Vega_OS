// SPDX-License-Identifier: GPL-3.0-only
#pragma once
using RamOutput=void(*)(const char*);
void psram_report(RamOutput);
void psram_test(RamOutput);

void himem_report(RamOutput);
void himem_test(RamOutput);
