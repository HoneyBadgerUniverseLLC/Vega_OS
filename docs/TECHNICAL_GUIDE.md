# Vega/OS Technical Guide

The [user guide](USER_GUIDE.md) describes practical use. This guide is
for embedded programmers interested in the current development baseline
and how a standalone VGA machine fits on an ESP32.

## Device, boot and resource topology

The LILYGO TTGO VGA32 V1.4 uses an ESP32-PICO-D4-class chip, VGA and PS/2
through FabGL2, SD, serial debug and optional Wi-Fi. Actual board revision,
flash and PSRAM must be measured. The documented board had 8 MiB
physical PSRAM, roughly 4 MiB mapped and the remainder through a
32 KiB bank window. Internal SRAM and DMA-capable heap are scarce;
DMA is a subset of internal memory, not extra capacity. Keep timing
critical VGA and driver buffers internal. AppBuffer owns mapped PSRAM
and fails instead of silently consuming internal heap. Do not retain
bank-window pointers after unmap or hand them to a DMA driver.
See [memory architecture](memory.md) and [PSRAM qualification](psram.md).

The ESP-IDF entry is under main/, platform-independent logic under src/
and include/, application engines under apps/, host utilities and
regression tests under tools/ and tests/. Keep viewport logic independent
of nominal signal resolution; graphics adapt to the drawable viewport.
[Video](video.md), [input](input.md), [diagnostics](diagnostics.md) and
[VNC bench notes](vnc-lab.md) describe their respective experiments.

## Shell, I/O and application lifecycle

Shell commands normalize card paths under /VEGA and allow writes only
under /DATA. Existing files are not overwritten by cp/mv/write; deletion
requires explicit -f and handles only regular files. Bounds include
64 KiB input, 8 KiB output, 255-byte lines, 128 entries/rows depending
on the utility and at most four pipeline stages. Scripts share the
current directory, stop on error, are limited to 4 KiB and 32 lines,
and do not provide rollback. Session variables are limited and
expansion is literal. There is no POSIX process model or executable
loader. See [shell](shell.md) for exact command contracts.

One foreground application owns keyboard/display. Notes uses a 64 KiB
external buffer and create-only save, not atomic replacement. Paint has
no persistence; TesseraGrid and Reversi have portable models and native
frontends. PILOT's bounded shared engine has 24 lines, 63 characters per
line, 14-character strings and 4096 execution steps across waits.
The [app guide](applications.md) and [universal application notes](UNIVERSAL_APPS.md)
document the launch and test scope. Burrows is a viewport-aware launcher,
not a multitasking window manager.

## Transport and security

[Remote](remote.md) documents authenticated TLS and USB pairing,
with host credential storage and bounded command access. [Protocol](protocol.md)
defines messages and [network](network.md) describes Wi-Fi/DHCP and
network memory tradeoffs. Keep remote control off until deliberately
enabled; do not expose unauthenticated services. Local PILOT is not a
remote input target. Do not log credentials. Vega and Lyra share
portable application models, not board drivers or identical pin maps.

## Reproduce a build and verify safely

Requirements are ESP-IDF 6.1+ and FabGL2 2.0.0. From the source root:

    idf.py set-target esp32
    idf.py reconfigure
    python3 tools/patch_fabgl.py
    idf.py build
    make test

Check the generated image fits the factory application partition.
Use [hardware](hardware.md) to verify the actual GPIO map, exact
serial device, recovery full-flash backup and power arrangement
before any authorized flash. Write only disposable test cards; the
SD preparation tool takes a path and does not establish hardware
qualification. No automatic flash/erase or board reset.

For diagnostics capture SYS, MEM, boot-stage heap logs, PSRAM TEST and
HIMEM TEST as appropriate. Measure internal/DMA low-water marks and
largest blocks separately; repeat app and network launch/exit. Compare
the same artifact and board configuration. The numbered 1.0.0 firmware at 5097e43 was independently flash-verified
and smoke-tested after the physical acceptance at 85e73c3. See
[lab notes](lab-notes.md) for actual evidence, [roadmap](roadmap.md) for
future capabilities. Document physical result, build/host test and
unverified design separately.
