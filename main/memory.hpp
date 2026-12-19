// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstddef>
#include <cstdint>
namespace vega {
struct HeapStats {
    size_t internal_free, internal_largest, internal_min;
    size_t dma_free, dma_largest;
    size_t external_total, external_free, external_largest;
};
// Provisional startup limits for the low-buffer station configuration.
constexpr bool wifi_budget_ok(const HeapStats& m) {
    return m.internal_free>=48000 && m.dma_free>=32000 && m.dma_largest>=4096;
}
// Preserve the established internal-memory guard for the TLS listener.
constexpr bool remote_budget_ok(const HeapStats& m) { return m.internal_free>=12288; }
HeapStats memory_stats();
void memory_log(const char* stage);
void memory_report(void(*out)(const char*));
// Task-context application data only. No silent fallback into internal RAM.
class AppBuffer {
    void* ptr_=nullptr;
public:
    explicit AppBuffer(size_t bytes);
    ~AppBuffer();
    AppBuffer(const AppBuffer&)=delete;
    AppBuffer& operator=(const AppBuffer&)=delete;
    void* data() const {return ptr_;}
    explicit operator bool() const {return ptr_!=nullptr;}
};
}
