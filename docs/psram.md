# External RAM diagnostic

Board: VGA32 V1.4, ESP32-PICO-D4 rev 1.1. The LILYGO schematic shows IPS6404 U10 (64 Mbit); population and capacity were subsequently confirmed on hardware (see qualification below). SolarOS's matching board config enables 40 MHz PSRAM and does not override the PICO chip-select default. Start with ESP-IDF's default GPIO10 PSRAM CS, 40 MHz flash/RAM, automatic detection and revision-1 cache workaround. Do not change GPIO or flash voltage/eFuses.

Use capability allocation. The original lab configuration kept ordinary malloc, VGA DMA and task stacks internal by default. The newer memory service places Vega-owned application buffers in PSRAM and asks ESP-IDF to prefer PSRAM for eligible Wi-Fi/lwIP allocations; legacy driver defaults remain unchanged. Missing PSRAM is tolerated; a boot memory-test failure may still abort. Retain known-good firmware for recovery.

Commands:
- MEM: current internal/DMA/external free heap.
- PSRAM: initialized state, detected size returned by IDF, mapped external heap, free heap and largest external block.
- PSRAM TEST: allocate up to 3 MiB of external heap, leave 64 KiB headroom in the largest block, write/read two address-dependent patterns, release buffer. No SD or flash writes.

First boot with Wi-Fi off; capture serial log and VGA output. Run PSRAM TEST, then DIR and TESSERA, then test Wi-Fi separately. On classic ESP32, 8 MiB installed does not mean 8 MiB of directly mapped heap; approximately 4 MiB may be addressable with this configuration. Bank switching is a separate future experiment. The initial boot qualification is recorded below; the interactive stress test is recorded below.

References:
- https://github.com/LilyGO/FabGL/blob/master/Schematic/vga32_v1.4.pdf
- https://github.com/nilseuropa/solar_os/blob/main/sdkconfig.defaults.ttgo_vga32_v14
- https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-guides/external-ram.html

ESP-IDF 6.1 build compatibility: enabling the rev1 PSRAM cache workaround exposes deprecated volatile increment/decrement expressions in the SDK spinlock header under C++26. The project makes that C++ warning nonfatal only while the workaround is enabled; all other warnings retain their normal treatment. No locking behavior or SDK code is changed.

## Hardware qualification — 2026-12-08 (local time)

Firmware commit `6bed198`, Actions run `48230386098`, flashed at 115200 baud. All three images verified. Serial boot log from the actual ESP32-PICO-D4 rev 1.1 reports:

```text
esp_psram: Found 8MB PSRAM device
esp_psram: Speed: 40MHz
esp_psram: PSRAM initialized, cache is in low/high (2-core) mode.
esp_psram: Virtual address not enough for PSRAM, map as much as we can. 4MB is mapped
esp_psram: SPI SRAM memory test OK
esp_psram: Adding pool of 4096K of PSRAM memory to heap allocator
vega-sd: Boot banner: read successfully
```

8 MiB physical external RAM confirmed; 4 MiB mapped into heap. Startup memory test passed. The remaining 4 MiB is not directly available and bank switching is untested. VGA output and keyboard input were confirmed by the interactive test below. Native TesseraGrid graphics and simulation were subsequently observed (see [lab notes](lab-notes.md)). Wi-Fi and extended stability testing remain pending.

### Interactive memory test

The physical VGA terminal reported 8,388,608 bytes detected, 4,194,304 bytes mapped, 4,189,156 bytes free, and a largest block of 4,128,768 bytes. `PSRAM TEST` passed on 3,145,728 bytes in 2,934 ms, using two address-dependent patterns; the buffer was released and the shell prompt returned. Free internal RAM: 67,588 bytes; DMA-capable free RAM: 60,936 bytes. SD mounted.

[Photograph of the actual test result](images/psram-test.webp).

## Banked RAM experiment (development branch)

HIMEM reports the SDK's banked capacity and free bytes. HIMEM TEST reserves
one 32 KiB mapping window and tests up to 4 MiB of available banked RAM.
It writes every bank before verifying any, using two address-dependent
patterns to detect aliasing. It releases allocations on normal completion.
An unmap failure requires reboot. No SD or flash writes occur in the test.

The window reduces directly mapped heap; do not assume all physical RAM is
simultaneously addressable. Test with Wi-Fi off first, record MEM and HIMEM
before and after, repeat the test, then exercise VGA, SD and TesseraGrid.
No hardware results yet. Keep the original image for recovery.

Reference: https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/system/himem.html
