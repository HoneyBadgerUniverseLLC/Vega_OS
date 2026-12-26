# Vega/OS

<!-- hbu-portfolio-badges -->
[![Firmware](https://github.com/James-HoneyBadger/Vega_OS/actions/workflows/firmware.yml/badge.svg?branch=main)](https://github.com/James-HoneyBadger/Vega_OS/actions/workflows/firmware.yml) [![Release](https://img.shields.io/github/v/release/James-HoneyBadger/Vega_OS?include_prereleases)](https://github.com/James-HoneyBadger/Vega_OS/releases) [![License](https://img.shields.io/github/license/James-HoneyBadger/Vega_OS)](https://github.com/James-HoneyBadger/Vega_OS/blob/main/LICENSE)
<!-- /hbu-portfolio-badges -->

[Project Wiki](https://github.com/James-HoneyBadger/Vega_OS/wiki)

[Start here: User guide](docs/USER_GUIDE.md) | [Technical guide](docs/TECHNICAL_GUIDE.md)

A small native OS for the LILYGO TTGO VGA32 V1.4 (ESP32). I bought the board for about $15, forgot about it, and decided to see what it could do. The aim is a standalone computer with the sort of functionality we had in the late 1990s.

## Vega/OS 1.0.0

[Download firmware and source](https://github.com/James-HoneyBadger/Vega_OS/releases/tag/v1.0.0) for the LILYGO TTGO VGA32 V1.4.

Vega is a standalone hobby computer with a native shell, Burrows graphical launcher, TesseraGrid cellular automata, Paint, Reversi, HB PILOT programming, FAT32 SD storage, and optional authenticated TLS remote access. The board has 8 MiB PSRAM (about 4 MiB mapped, the remainder banked).

The standard classic firmware was physically qualified, independently flash-verified, and smoke-tested at version 1.0.0. The release binary is the exact CI artifact from `5097e43`; the release source adds only documentation and SD template metadata. See [qualification and results](docs/QUALIFICATION_1_0.md) and [lab notes](docs/lab-notes.md).

Start with the [user guide](docs/USER_GUIDE.md) and [hardware and recovery notes](docs/hardware.md). Back up the existing flash and SD card before installation; do not erase or overwrite an existing configuration. VNC and alternate video profiles remain experimental; Bluetooth is not included in the standard build.

## First light — December 8, 2026

| First light | PSRAM first light |
| --- | --- |
| <img src="docs/images/first-light.webp" alt="First Vega/OS boot on the original workbench" width="480"> | <img src="docs/images/psram-test.webp" alt="Vega/OS reporting 8 MiB PSRAM and a successful 3 MiB stress test" width="480"> |
| Initial boot, external RAM not enabled | 8 MiB detected, 4 MiB mapped, 3 MiB stress test passed |

[Original first-light photo](docs/images/first-light.webp) · [Original PSRAM test photo](docs/images/psram-test.webp)

*A completely unnecessary computer that absolutely needed to exist.*

## TesseraGrid

![TesseraGrid running natively on Vega/OS, with the Life simulation at generation 88](docs/images/tesseragrid-first-light.webp)

*TesseraGrid: the traditional Honey Badger OS rite of passage.*

Built into the firmware. Type `TESSERA` at the prompt.

## Build — Vega/OS 1.0.0 (VGA32)

ESP-IDF 6.1 and FabGL2 2.0.0:

```sh
idf.py set-target esp32
idf.py reconfigure
python3 tools/patch_fabgl.py
idf.py build
```

Run `make test` for host tests. See the [hardware notes](docs/hardware.md) before flashing. Prepare a FAT32 card with `python3 tools/prepare_sd.py /Volumes/Vega_OS` (adjust the path for your card).

[Builds](https://github.com/James-HoneyBadger/Vega_OS/actions/workflows/firmware.yml) | [Applications](docs/applications.md) | [Memory tests](docs/psram.md) | [Networking](docs/network.md) | [Roadmap](docs/roadmap.md) | [Lab notes](docs/lab-notes.md) | [Protocol](docs/protocol.md) | [Development](AGENTS.md)

Personally maintained by James Temple. Existing copyright notices remain in effect. Original Vega/OS code is [GPL-3.0-only](LICENSE). Independently authored [TesseraGrid code](apps/tesseragrid/LICENSE) is MIT; [HB PILOT notices](apps/pilot/NOTICE.md) preserve its GPLv3 and historical MIT terms. Third-party dependencies and combined firmware retain their applicable terms.

The native [Unix-like shell](docs/shell.md) and Burrows launcher provide two complementary ways to use Vega.

[Memory architecture and hardware qualification plan](docs/memory.md).

[Universal applications: HB PILOT and TesseraGrid](docs/UNIVERSAL_APPS.md)

## Community

Join the [Honey Badger Universe Discord](https://discord.gg/Vu2sq8WYbN) for informal project discussion. Please use GitHub for reproducible bug reports and source changes.
