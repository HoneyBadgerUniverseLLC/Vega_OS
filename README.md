# Vega/OS

[Start here: User guide](docs/USER_GUIDE.md) | [Technical guide](docs/TECHNICAL_GUIDE.md)

A small native OS for the LILYGO TTGO VGA32 V1.4 (ESP32). I bought the board for about $15, forgot about it, and decided to see what it could do. The aim is a standalone computer with the sort of functionality we had in the late 1990s.

Vega/OS 1.0.0 is a release candidate for the single tested Vega board. It provides a native command shell, Burrows graphical launcher, TesseraGrid, Paint, Reversi, HB PILOT, FAT32 SD files and optional authenticated Wi-Fi remote access. The board has 8 MiB PSRAM (about 4 MiB mapped, the remainder banked).

On the physical qualification build at `85e73c3`, the owner confirmed keyboard/mouse, all six Burrows tiles and application return paths, local PILOT, repeated restarts and normal use. Authenticated TLS reconnect and exact small/4 KiB file transfer checks passed. The final version-numbered binary still requires exact-image verification. See [lab notes](docs/lab-notes.md) and [qualification](docs/QUALIFICATION_1_0.md). VNC and alternate video profiles remain experimental; Bluetooth is not included in the standard build.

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

## Build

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
