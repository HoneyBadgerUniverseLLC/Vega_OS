# Vega/OS

[Start here: User guide](docs/USER_GUIDE.md) | [Technical guide](docs/TECHNICAL_GUIDE.md)

A small native OS for the LILYGO TTGO VGA32 V1.4 (ESP32). I bought the board for about $15, forgot about it, and decided to see what it could do. The aim is a standalone computer with the sort of functionality we had in the late 1990s.

## One project, two generations

| Edition | Hardware | Status |
| --- | --- | --- |
| **Vega/OS** | LILYGO TTGO VGA32 V1.4 | Version 1.0.0 — physically qualified on the reference board |
| **Vega2/OS** | General-purpose classic ESP32 development boards, initially the Freenove breakout | In development — not yet released |

### Vega2/OS (in development)

Vega2/OS is the next generation of this same project, formerly referred to as Vega/OS Headless and Deluxe during planning. It extends the shared Vega shell, HB PILOT, networking and TesseraGrid foundations into a modular electronics workstation. The original VGA32 edition remains supported as its own hardware target.

The development roadmap includes:

- Serial console, Wi-Fi, persistent flash storage and a hardware abstraction layer.
- GPIO, ADC, PWM, SPI and I²C services.
- RGB OLED, character LCD, LED matrix and seven-segment displays.
- Sensors, input devices, RFID and real-time clock support.
- Motor and servo control with explicit safety interlocks.
- HB PILOT hardware extensions for programmable experiments.

These are development goals, not a claim of implemented or physically qualified peripheral support. Firmware and hardware installation instructions for Vega2/OS will be provided only after qualification. Existing Vega/OS 1.0.0 downloads remain for the VGA32 board only.

## Vega/OS 1.0.0

[Download firmware and source](https://github.com/HoneyBadgerUniverseLLC/Vega_OS/releases/tag/v1.0.0) for a single tested LILYGO TTGO VGA32 V1.4 board.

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

[Builds](https://github.com/HoneyBadgerUniverseLLC/Vega_OS/actions/workflows/firmware.yml) | [Applications](docs/applications.md) | [Memory tests](docs/psram.md) | [Networking](docs/network.md) | [Roadmap](docs/roadmap.md) | [Lab notes](docs/lab-notes.md) | [Protocol](docs/protocol.md) | [Development](AGENTS.md)

Honey Badger Universe LLC. Original Vega/OS code is [GPL-3.0-only](LICENSE). Independently authored [TesseraGrid code](apps/tesseragrid/LICENSE) is MIT; [HB PILOT notices](apps/pilot/NOTICE.md) preserve its GPLv3 and historical MIT terms. Third-party dependencies and combined firmware retain their applicable terms.

The native [Unix-like shell](docs/shell.md) and Burrows launcher provide two complementary ways to use Vega.

[Memory architecture and hardware qualification plan](docs/memory.md).

[Universal applications: HB PILOT and TesseraGrid](docs/UNIVERSAL_APPS.md)
