# Vega/OS

Vega/OS is a native operating system for the LILYGO TTGO VGA32 V1.4 (ESP32), developed on a Mac Studio M5 Max. It is intended primarily as a standalone miniature personal computer, with a secondary role as an intelligent peripheral for other Honey Badger systems.

Vega/OS is in early development. The system boots on real hardware and provides an interactive VGA console, PS/2 keyboard input, FAT32 SD card access, external memory management, and a built-in graphical application. It is part of the Honey Badger operating system family.

**Running on real hardware since December 8, 2026.**

## Before and after — December 8, 2026

| First light | PSRAM first light |
| --- | --- |
| <img src="docs/images/first-light.webp" alt="First Vega/OS boot on the original workbench" width="480"> | <img src="docs/images/psram-test.webp" alt="Vega/OS reporting 8 MiB PSRAM and a successful 3 MiB stress test" width="480"> |
| Initial boot, external RAM not enabled | 8 MiB detected, 4 MiB mapped, 3 MiB stress test passed |

[Original first-light photo](docs/images/first-light.webp) · [Original PSRAM test photo](docs/images/psram-test.webp)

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
| 8 MiB PSRAM detection and 3 MiB stress test | Passed |
| Native TesseraGrid graphics and simulation | Passed |

The initial firmware is approximately 368 KiB. The first boot reported 142,616 bytes of free internal RAM, including 77,976 bytes of DMA-capable RAM. No PSRAM was reported because initialization had not yet been enabled.

Commands exercised on the physical board: `HELP`, `DIR`, `VER`, `MEM` and `HELLO`. The latter displays a sample BASIC source file; the interpreter is not implemented yet.

Mouse input, audio, graphical desktop and coprocessor mode are future development targets. Wi-Fi support is implemented but awaits hardware qualification.

## TesseraGrid

![TesseraGrid running natively on Vega/OS, with the Life simulation at generation 88](docs/images/tesseragrid-first-light.webp)

*TesseraGrid: the traditional Honey Badger OS rite of passage.*

TesseraGrid is compiled directly into the firmware, not installed as a separate application. It is the first firmware-resident TesseraGrid in the Honey Badger OS family: a little Easter egg with an entire cellular universe inside. The native VGA port runs on the physical VGA32 board. The photograph shows Conway's Life at generation 88, population 297, with wrapping enabled. Type `TESSERA` at the shell. See [the application notes](apps/tesseragrid/README.md). Individual controls and extended stability remain to be tested.

## Native applications

The next firmware adds `APPS`, `CALC`, `CALENDAR`, `FILES`, `VIEW`, `HEX`, `NOTES` and `PAINT`. These are firmware-resident tools, with a PSRAM-backed scratchpad and an SD user-data directory. The application core passes host tests; physical hardware qualification of the new tools is pending. See the [application suite and development plan](docs/applications.md).

## External RAM diagnostic

The physical board has 8 MiB of PSRAM, of which 4 MiB is directly mapped. `PSRAM TEST` successfully wrote and verified 3,145,728 bytes with two address-dependent patterns in 2.934 seconds. Bank switching for the remaining memory is untested. See [memory qualification](docs/psram.md).

## Networking and system control

The current firmware includes `SYS`, `WIFI SCAN`, `WIFI CONNECT`, `WIFI LEGACY`, `WIFI STATUS`, `WIFI OFF` and `IP`. The radio stays off at boot. No credential persistence or remote services. On-device Wi-Fi testing is still pending. See [network lab notes](docs/network.md) before testing.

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
