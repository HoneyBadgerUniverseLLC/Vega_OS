# Vega/OS

An experimental operating environment for the LILYGO TTGO VGA32 V1.4 (ESP32), developed on a Mac Studio M5 Max. The idea is to see how far this little board can go, both as a standalone computer and as an intelligent peripheral for other Honey Badger systems.

**Running on real hardware since December 8, 2026.**

## First light — December 8, 2026

![Vega/OS on real hardware, green VGA terminal, VGA32 board and the original workbench](docs/images/first-light.webp)

*A completely unnecessary computer that absolutely needed to exist.*

A board from the parts drawer, a PS/2 keyboard, a VGA monitor and a 4 GB microSD card. No particular reason not to.

Vega/OS 0.1.0-dev boots from onboard flash, displays its startup banner from the SD card and presents an interactive command prompt.

| Hardware test | Result |
| --- | --- |
| ESP32-PICO-D4 boot | Passed |
| VGA terminal output | Passed |
| PS/2 keyboard input | Passed |
| FAT32 SD mount and startup file | Passed |
| Directory listing and file reading | Passed |
| Version and memory reporting | Passed |

The initial firmware is approximately 368 KiB. The first boot reported 142,616 bytes of free internal RAM, including 77,976 bytes of DMA-capable RAM. No PSRAM was reported.

Commands exercised on the physical board: `HELP`, `DIR`, `VER`, `MEM` and `HELLO`. The latter displays a sample BASIC source file; the interpreter is not implemented yet.

Mouse input, audio, networking, graphical desktop and coprocessor mode are future development and testing targets.

## TesseraGrid

The native VGA port compiles successfully. Type `TESSERA` at the shell in firmware containing the application. See [the application notes](apps/tesseragrid/README.md). Hardware qualification pending.

## External RAM diagnostic

PSRAM initialization and the `PSRAM` / `PSRAM TEST` commands are experimental. See [memory qualification](docs/psram.md). Actual external capacity is not yet confirmed.

## Networking and system control

The next experimental build adds `SYS`, `WIFI SCAN`, `WIFI CONNECT`, `WIFI LEGACY`, `WIFI STATUS`, `WIFI OFF` and `IP`. The radio stays off at boot. No credential persistence or remote services. See [network lab notes](docs/network.md) before testing.

## Build

Activate ESP-IDF 6.1 with ESP32 support and run:

    idf.py set-target esp32
    idf.py reconfigure
    python3 tools/patch_fabgl.py
    idf.py build

The initial firmware uses FabGL2 2.0.0 with a DAC HAL compatibility patch. Run `make test` for host-only protocol tests. Read [bring-up notes](docs/hardware.md) before any flash operation. The [firmware workflow](https://github.com/HoneyBadgerUniverseLLC/Vega_OS/actions/workflows/firmware.yml) builds the ESP32 image.

## System data card

Use a FAT32 card. Run `python3 tools/prepare_sd.py /Volumes/Vega_OS` to stage the initial data files (no overwrites). The firmware reads the first line of `VEGA/SYSTEM/BOOT.TXT` and displays it on VGA, or falls back to an internal message. The firmware itself boots from onboard flash.

[Roadmap](docs/roadmap.md) | [Lab notes](docs/lab-notes.md) | [Protocol](docs/protocol.md) | [Development instructions](AGENTS.md)

Honey Badger Universe LLC. GPL-3.0-only.
