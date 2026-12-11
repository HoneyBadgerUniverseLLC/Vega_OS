// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>
namespace vega {
inline constexpr uint8_t theme_count=4;
inline constexpr uint8_t default_theme=2;
constexpr uint8_t boot_theme(){return default_theme;}
}
