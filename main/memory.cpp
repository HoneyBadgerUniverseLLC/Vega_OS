// SPDX-License-Identifier: GPL-3.0-only
#include "memory.hpp"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include <cstdio>
namespace vega {
namespace {
constexpr uint32_t internal=MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT;
constexpr uint32_t dma=MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA;
constexpr uint32_t external=MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT;
}
HeapStats memory_stats() {
    return {heap_caps_get_free_size(internal),heap_caps_get_largest_free_block(internal),
            heap_caps_get_minimum_free_size(internal),heap_caps_get_free_size(dma),
            heap_caps_get_largest_free_block(dma),heap_caps_get_total_size(external),
            heap_caps_get_free_size(external),heap_caps_get_largest_free_block(external)};
}
void memory_log(const char* stage) {
    auto m=memory_stats();
    ESP_LOGI("vega-mem","%s: internal=%zu largest=%zu min=%zu DMA=%zu largest=%zu PSRAM=%zu/%zu largest=%zu",
             stage,m.internal_free,m.internal_largest,m.internal_min,m.dma_free,m.dma_largest,
             m.external_free,m.external_total,m.external_largest);
}
void memory_report(void(*out)(const char*)) {
    auto m=memory_stats();char b[144];
    snprintf(b,sizeof b,"Internal 8-bit: %zu free / %zu largest / %zu low-water\r\n",
             m.internal_free,m.internal_largest,m.internal_min);out(b);
    snprintf(b,sizeof b,"DMA internal: %zu free / %zu largest\r\n",m.dma_free,m.dma_largest);out(b);
    snprintf(b,sizeof b,"Mapped PSRAM: %zu / %zu free / %zu largest\r\n",
             m.external_free,m.external_total,m.external_largest);out(b);
}
AppBuffer::AppBuffer(size_t bytes) {
    if(bytes)ptr_=heap_caps_calloc(1,bytes,external);
}
AppBuffer::~AppBuffer(){if(ptr_)heap_caps_free(ptr_);}
}
