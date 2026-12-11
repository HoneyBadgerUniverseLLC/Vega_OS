// SPDX-License-Identifier: GPL-3.0-only
#include "theme_policy.hpp"
#include <cassert>
int main(){static_assert(vega::default_theme==2);for(unsigned i=0;i<256;++i)assert(vega::validated_theme(static_cast<uint8_t>(i))==(i<4?i:2));}
