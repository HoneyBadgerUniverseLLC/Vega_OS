# Lab notes

- Target identified from PCB label; chip/flash/PSRAM not interrogated.
- Initial Mac check did not show an identifiable VGA32 USB serial device.
- FabGL2 2.0.0 requires ESP-IDF 6.1+.
- Firmware build and board tests pending.

- 2026-12-08: 8 SD payload files copied and SHA-256 verified on Mac. Host protocol tests passed. ESP-IDF not on PATH; no firmware or on-device tests yet.

- Physical board booted existing graphical audio demo. esptool detected ESP32-PICO-D4 revision 1.1, 4 MB flash. First CI build failed on obsolete FabGL DAC HAL calls; added ESP-IDF 6.1 compatibility patch. Backup at 460800 baud failed; retry at 115200 underway. No writes to board.
