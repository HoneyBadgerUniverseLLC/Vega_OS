# External RAM diagnostic

Board: VGA32 V1.4, ESP32-PICO-D4 rev 1.1. The LILYGO schematic shows IPS6404 U10 (64 Mbit); actual population and capacity remain unverified. SolarOS's matching board config enables 40 MHz PSRAM and does not override the PICO chip-select default. Start with ESP-IDF's default GPIO10 PSRAM CS, 40 MHz flash/RAM, automatic detection and revision-1 cache workaround. Do not change GPIO or flash voltage/eFuses.

Use capability allocation only. Keep ordinary malloc, VGA DMA, stack and existing services internal by default. Missing PSRAM is tolerated; a boot memory-test failure may still abort. Retain known-good firmware for recovery.

Commands:
- MEM: current internal/DMA/external free heap.
- PSRAM: initialized state, detected size returned by IDF, mapped external heap, free heap and largest external block.
- PSRAM TEST: allocate up to 3 MiB of external heap, leave 64 KiB headroom in the largest block, write/read two address-dependent patterns, release buffer. No SD or flash writes.

First boot with Wi-Fi off; capture serial log and VGA output. Run PSRAM TEST, then DIR and TESSERA, then test Wi-Fi separately. On classic ESP32, 8 MiB installed does not mean 8 MiB of directly mapped heap; approximately 4 MiB may be addressable with this configuration. Bank switching is a separate future experiment. All board-specific results pending physical test.

References:
- https://github.com/LilyGO/FabGL/blob/master/Schematic/vga32_v1.4.pdf
- https://github.com/nilseuropa/solar_os/blob/main/sdkconfig.defaults.ttgo_vga32_v14
- https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-guides/external-ram.html

ESP-IDF 6.1 build compatibility: enabling the rev1 PSRAM cache workaround exposes deprecated volatile increment/decrement expressions in the SDK spinlock header under C++26. The project makes that C++ warning nonfatal only while the workaround is enabled; all other warnings retain their normal treatment. No locking behavior or SDK code is changed.
