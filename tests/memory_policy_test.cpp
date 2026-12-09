// SPDX-License-Identifier: GPL-3.0-only
#include "memory.hpp"
#include <cassert>
#include <cstdio>
int main() {
    vega::HeapStats m{};
    m.internal_free=48000;m.dma_free=32000;m.dma_largest=4096;
    assert(vega::wifi_budget_ok(m));
    --m.internal_free;assert(!vega::wifi_budget_ok(m));++m.internal_free;
    --m.dma_free;assert(!vega::wifi_budget_ok(m));++m.dma_free;
    --m.dma_largest;assert(!vega::wifi_budget_ok(m));
    m.external_free=4000000;assert(!vega::wifi_budget_ok(m));
    puts("Memory policy checks passed");
}
