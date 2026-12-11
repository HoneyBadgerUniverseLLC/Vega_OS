# Vega video profiles

VGA Classic (640x480 at 60 Hz, 16 colors) is the default. The desktop uses a
muted teal background, navy selection, gray panels and black/white contrast.
Paint keeps its 32x24 sketchpad and now exposes sixteen inks. Press 0-9 or
[ and ] to select ink, WASD to move, Space to draw, C to clear, Q/Esc to quit.
The Mac preview accepts all sixteen ink values.

Experimental alternate firmware profiles (build-time only):

| CMake profile | Timing | Colors | Packed full frame |
| --- | --- | ---: | ---: |
| classic | 640x480 60 Hz | 16 | 150 KiB |
| productivity | 800x600 56 Hz | 8 | 175.8 KiB |
| professional | 1024x768 60 Hz | 4 | 192 KiB |
| monochrome | 1024x768 60 Hz | 2 | 96 KiB |

Build with separate build directories using ESP-IDF 6.1, for example:

    idf.py -B build-classic -DVEGA_VIDEO_PROFILE=classic reconfigure
    python3 tools/patch_fabgl.py
    idf.py -B build-classic build

Substitute a different profile and build directory for each experimental
image. Do not flash experimental images until firmware builds, exact board
identity, verified backup and maintainer authorization are established.
The same app interfaces accept the selected controller. Lower-color
profiles quantize application colors; contrast, palette legibility, Wi-Fi,
TLS, monitor sync and actual drawable height must be tested independently.
The console is not a full window manager and there is no live mode switching.
Reversi scales its board to the actual drawable viewport (minimum 320x232)
and supports PS/2 mouse clicks for placing pieces. SYS/MEM report both
timing dimensions and actual canvas dimensions. No full-frame allocation
or monitor compatibility is promised by the requested timing alone.

GREEN (green on black) is selected at every boot. THEME DEFAULT returns
to Green; THEME SINCLAIR selects black on bright white. Theme changes are
session-only. The terminal owns its colors; direct graphics restore those
colors before returning to text. FabGL's clear command uses the full canvas
clear and resets the glyph map; text, erasure and scroll use terminal colors.
