// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>
#include <cstddef>
namespace vega {
bool calculate(const char* expression,int64_t& result);
bool parse_month(const char* input,int& year,int& month);
int month_days(int year,int month);
int first_weekday(int year,int month); // Sunday = 0
bool safe_filename(const char* name); // portable FAT 8.3 user filenames
}
