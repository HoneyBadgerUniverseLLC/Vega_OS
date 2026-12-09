# Vega/OS

An experimental operating environment for the LILYGO TTGO VGA32 V1.4 (ESP32). Exploring the board as a standalone computer and as an intelligent peripheral for Pico/OS and other HB systems.

Early development; no physical hardware qualification yet.

## Build

Activate ESP-IDF 6.1 or newer with ESP32 support, then run:

    idf.py set-target esp32
    idf.py build

The initial firmware uses FabGL2 2.0.0. Run `make test` for host-only protocol tests. Read [bring-up notes](docs/hardware.md) before any flash operation.

[Roadmap](docs/roadmap.md) | [Protocol](docs/protocol.md) | [Development instructions](AGENTS.md)

Honey Badger Universe LLC. GPL-3.0-only.
