// SPDX-License-Identifier: GPL-3.0-only
#include "psram_lab.hpp"
#include "esp_psram.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <cstdio>
#include <cstdint>
#include <algorithm>
#include <initializer_list>

namespace {
constexpr uint32_t caps=MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT;
uint32_t pattern(size_t i,uint32_t seed) {
    uint32_t v=uint32_t(i)^seed;v^=v>>16;v*=0x7feb352du;
    v^=v>>15;v*=0x846ca68bu;return v^(v>>16);
}
}
void psram_report(RamOutput out) {
    char b[160];
    snprintf(b,sizeof b,"PSRAM: %s\r\nDetected capacity (IDF): %zu bytes\r\n",
        esp_psram_is_initialized()?"initialized":"unavailable",esp_psram_get_size());out(b);
    snprintf(b,sizeof b,"Mapped heap: %zu bytes\r\nFree: %zu bytes\r\nLargest block: %zu bytes\r\n",
        heap_caps_get_total_size(caps),heap_caps_get_free_size(caps),heap_caps_get_largest_free_block(caps));out(b);
}
void psram_test(RamOutput out) {
    psram_report(out);
    if(!esp_psram_is_initialized()){out("No initialized PSRAM to test.\r\n");return;}
    size_t largest=heap_caps_get_largest_free_block(caps);
    if(largest<128*1024){out("Insufficient contiguous PSRAM.\r\n");return;}
    size_t bytes=std::min(largest-64*1024,size_t(3*1024*1024))&~size_t(3);
    auto* mem=static_cast<volatile uint32_t*>(heap_caps_malloc(bytes,caps));
    if(!mem){out("External allocation failed.\r\n");return;}
    char b[128];snprintf(b,sizeof b,"Testing %zu bytes (two address-dependent patterns)...\r\n",bytes);out(b);
    int64_t start=esp_timer_get_time();size_t n=bytes/4;bool ok=true;
    for(uint32_t seed: {uint32_t(0x13579bdf),uint32_t(0xeca86420)}){
        for(size_t i=0;i<n;++i){mem[i]=pattern(i,seed);if((i&4095)==4095)vTaskDelay(1);}
        for(size_t i=0;i<n;++i){
            if(mem[i]!=pattern(i,seed)){snprintf(b,sizeof b,"FAIL at offset %zu\r\n",i*4);out(b);ok=false;break;}
            if((i&4095)==4095)vTaskDelay(1);
        }
        if(!ok)break;
    }
    heap_caps_free(const_cast<uint32_t*>(mem));
    snprintf(b,sizeof b,"%s: %zu bytes; %lld ms. Buffer released.\r\n",ok?"PASS":"FAIL",bytes,(long long)((esp_timer_get_time()-start)/1000));out(b);
}
