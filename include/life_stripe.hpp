// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>

namespace vega {
// Eight columns, LSB first; 3-10 input rows including both halo rows.
// Return only the 1-8 interior rows. Fixed dead boundaries, Conway B3/S23.
// No allocation, storage access, network operation or persistent state.
inline bool life_stripe(const char* input, char (&output)[17]) {
    output[0] = 0;
    if (!input) return false;
    uint8_t rows[10]{};
    unsigned n = 0;
    auto hex = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    while (*input) {
        if (n == 10) return false;
        int hi = hex(*input++);
        if (hi < 0 || !*input) return false;
        int lo = hex(*input++);
        if (lo < 0) return false;
        rows[n++] = uint8_t(hi * 16 + lo);
    }
    if (n < 3) return false;
    auto cell = [&](int x, int y) -> unsigned {
        return x >= 0 && x < 8 && y >= 0 && y < int(n)
            ? (rows[y] >> x) & 1u : 0u;
    };
    constexpr char digits[] = "0123456789abcdef";
    unsigned pos = 0;
    for (unsigned y = 1; y + 1 < n; ++y) {
        unsigned row = 0;
        for (int x = 0; x < 8; ++x) {
            unsigned neighbors = 0;
            for (int dy = -1; dy <= 1; ++dy)
                for (int dx = -1; dx <= 1; ++dx)
                    if (dx || dy) neighbors += cell(x + dx, int(y) + dy);
            if (neighbors == 3 || (neighbors == 2 && cell(x, int(y))))
                row |= 1u << x;
        }
        output[pos++] = digits[row >> 4];
        output[pos++] = digits[row & 15];
    }
    output[pos] = 0;
    return true;
}
}
