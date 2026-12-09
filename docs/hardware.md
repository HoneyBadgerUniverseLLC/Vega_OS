# Hardware and bring-up

Target: TTGO VGA32 V1.4. Verify chip, actual flash and PSRAM. Manufacturer lists 4 MB flash and 520 KB SRAM.

References:
- https://lilygo.cc/products/fabgl-vga32
- https://components.espressif.com/components/fdivitto/fabgl
- https://www.fabglib.org/

## First connection

1. Connect with a data-capable micro-USB cable and compare ls /dev/cu.* before and after.
2. Use the installed esptool version's help for command spelling. Identify the exact device, chip and flash capacity with read-only commands. Bootloader entry may reset the running program.
3. Read the entire detected flash into an untracked backup; repeat read and compare SHA-256 hashes. Inspect security state and recovery limitations before any write.
4. Build and inspect image/partition fit; obtain explicit permission before flashing.
5. Connect VGA and PS/2 peripherals while powered off; test one subsystem at a time.

The exposed serial pins can overlap SD pins (GPIO2/12/13/14). Verify the schematic and actual board; no wiring assumptions. External GPIO logic must be 3.3 V with common ground; don't tie powered supply rails together. For a first Pico connection, consider Wi-Fi on a trusted test network if UART conflicts with SD.

V1.4 SD SPI candidate: MOSI 12, MISO 2, SCK 14, CS 13. This matches FabGL2 PICO-D4 defaults and the V1.4 board description at https://solar-os.eu/docs/manual/boards.html. Still requires physical verification. Mount never formats on failure.
