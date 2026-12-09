// SPDX-License-Identifier: GPL-3.0-only
#include "fabgl.h"
#include "storage.hpp"
#include "esp_log.h"
#include "esp_heap_caps.h"
#include "esp_chip_info.h"

static fabgl::VGA16Controller display;

extern "C" void app_main() {
    esp_chip_info_t chip{};
    esp_chip_info(&chip);
    ESP_LOGI("vega", "Vega/OS lab 0.1; cores=%d revision=%d", chip.cores, chip.revision);
    ESP_LOGI("vega", "Before video: internal=%zu DMA=%zu PSRAM=%zu",
        heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
        heap_caps_get_free_size(MALLOC_CAP_DMA),
        heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
    char banner[64]{};
    bool sd_ok=read_boot_banner(banner,sizeof(banner));
    display.begin();
    display.setResolution(VGA_640x480_60Hz);
    fabgl::Canvas canvas(&display);
    canvas.clear();
    canvas.drawText(16, 16, "HONEY BADGER UNIVERSE");
    canvas.drawText(16, 40, "Vega/OS - hardware lab");
    canvas.drawText(16, 64, "VISUAL SUBSYSTEM ONLINE");
    canvas.drawText(16, 88, sd_ok ? banner : "SD unavailable - internal boot");
    ESP_LOGI("vega", "After video: internal=%zu DMA=%zu",
        heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
        heap_caps_get_free_size(MALLOC_CAP_DMA));
}
