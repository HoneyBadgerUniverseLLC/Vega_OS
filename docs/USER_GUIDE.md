# Vega/OS User Guide

Vega/OS is a small experimental standalone computer based on a LILYGO
TTGO VGA32 V1.4. With a VGA monitor and PS/2 keyboard, it is intended
for simple files, calculations, programming, graphics and games.
Earlier firmware has booted and run TesseraGrid on real hardware;
the current 0.1.0 alpha candidate has not completed exact-image hardware
qualification. Treat new functions below as candidate features.

## Get started safely

Use the exact verified VGA32 V1.4 board, suitable power/data cable,
VGA monitor, PS/2 keyboard and a spare FAT32 SD card. Connect video
and input while powered off. No qualified installer is available yet.
If you already have a known-working Vega image, use it; otherwise
read [hardware and recovery](hardware.md) and the [technical guide](TECHNICAL_GUIDE.md)
before building, backing up or considering a flash. Do not erase the
original firmware or connect unfamiliar pins.

The prompt is `vega:/DATA$` in the newer native shell. Type a command
and press Enter. Commands are case-insensitive; filenames and arguments
retain case. Start with:

    HELP
    VER
    SYS
    MEM
    APPS

These show the available commands, build, device, memory and apps.
Earlier builds may not include every command. For an offline first session
you do not need Wi-Fi.

## Make a few useful things

| Task | Try |
| --- | --- |
| Calculate | CALC 12*34 |
| Print a calendar | CALENDAR 2026 12 (substitute your year/month) |
| Create a short note | NOTES IDEAS.TXT |
| List and view files | FILES, VIEW IDEAS.TXT |
| Draw a sketch | PAINT |
| Explore cellular automata | TESSERA |
| Two-player game | REVERSI |
| Try a small programming language | PILOT |
| Menu-driven launcher | BURROWS or STARTX |

For a note, use a new 8.3 filename, type your text, Enter starts a new
line, Ctrl+S saves and returns, Esc cancels. Notes is a create-only
scratchpad, not a full editor: Backspace only edits the current line.
It needs a mounted FAT card and external memory. A failed write can
leave an incomplete new file. Read it with VIEW IDEAS.TXT; the viewer
shows a bounded preview. Existing files are never intentionally replaced.

## Organize files

The native shell sees the card's /VEGA directory as its root. /DATA is
the writable user area. Prepare a spare card with the host preparation
tool described in the README; never select a valuable disk. With data
storage mounted, try:

    pwd
    ls -l
    cd /DATA
    mkdir PRACTICE
    cd PRACTICE
    write HELLO.TXT Hello Vega
    cat HELLO.TXT
    cp HELLO.TXT COPY.TXT
    ls

Choose new names if already present. Use cat for text, grep to search,
wc to count, and head/tail for selected lines. File operations are
bounded and cannot overwrite another file; writes are restricted to
/DATA. Keep copies on another computer, not merely the card. Save and
exit apps; wait until writes are finished before powering down.
See [shell reference](shell.md) for syntax and script examples.

## Graphics and programming

TESSERA opens the simulation; observe the generation and population as
the pattern evolves. The native graphics and running simulation were
observed on an earlier board build; physical control/exit and sustained
testing were still open. Follow on-screen controls and do not confuse a
photo of a running simulation with qualification of every input.

PAINT is a keyboard-controlled sketchpad: WASD moves, Space draws,
[ and ] select ink, C clears, Q/Esc exits. It does not save drawings
yet. REVERSI is a two-player prototype. BURROWS/STARTX is a graphical
launcher, not a complete window manager. Tab/WASD selects, Enter or
1–6 launches, and Esc at the launcher returns to the command line. Closing
a graphical app returns to Burrows; for Files, Resources and Calendar, press
Esc after reading the output. Direct shell launches return to the shell.
These return paths need candidate-specific physical retesting.

PILOT provides a simple text programming environment in the latest
development source. Try:

    T:HELLO FROM VEGA
    E:
    /RUN

/LIST shows source, /NEW clears it, /QUIT or Esc exits. Programs are
RAM-only and bounded to 24 lines; it is not a desktop interpreter.
See [universal applications](UNIVERSAL_APPS.md). The [application guide](applications.md)
distinguishes initial implementations from the roadmap.

## Networking and remote console (optional)

Use WIFI STATUS to inspect connectivity. Network use is opt-in; follow
[network setup](network.md) and [authenticated remote console](remote.md)
with a trusted local network. USB pairing is documented; credentials
must stay private. Avoid exposing a hardware-control service to the
Internet. The remote console is not a copy of the local VGA screen,
and not every local interactive app operates remotely.

## Troubleshooting

- No video: verify board revision and VGA monitor; don't change GPIO
  assignments without matching hardware evidence.
- Keyboard missing: connect with power off and check PS/2 identity.
- SD missing: check FAT32/spare card; mount does not format on failure.
- Note buffer unavailable: run MEM/PSRAM for resource diagnostics.
- Command unknown: check VER and HELP; candidate commands may be absent
  on older firmware.
- Unexpected reset: capture build and boot log, save the card, restore
  the known-good image only through the documented recovery path.

[Technical guide](TECHNICAL_GUIDE.md) | [Lab notes](lab-notes.md) |
[Roadmap](roadmap.md).
