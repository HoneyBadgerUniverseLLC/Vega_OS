// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>
namespace vega {
// Preserve persisted palette IDs across firmware updates.
inline constexpr uint8_t theme_count=4;
inline constexpr uint8_t default_theme=2;
inline constexpr uint8_t validated_theme(uint8_t saved){return saved<theme_count?saved:default_theme;}
}
