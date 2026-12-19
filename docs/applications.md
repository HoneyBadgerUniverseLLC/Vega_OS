# Vega/OS applications and system direction

Vega/OS is a standalone personal computer first, and an intelligent peripheral second. The long-term target is a compact, late-1990s-style computing environment: local files, productivity tools, programming, graphics, games, networking and a usable desktop. It is not a Windows clone and does not need a host for everyday use.

## Applications

| Application | Initial implementation | Next steps |
|---|---|---|
| Application menu | APPS command | Desktop launcher and application registry |
| Calculator | CALC, signed integer arithmetic | Decimal arithmetic, history, graphical keypad |
| Calendar | CALENDAR YYYY MM | RTC/NTP date, appointments, reminders |
| Files | FILES, bounded user directory listing | Navigation, copy, rename, explicit deletion confirmation |
| Viewer | VIEW, bounded text preview | Paging, find, multiple document formats |
| Hex viewer | HEX, bounded binary preview | Offset navigation, search |
| Notes | NOTES NAME.TXT, 64 KiB PSRAM scratchpad, create-only save | Open/edit/save existing files, undo, atomic replacement and recovery |
| Paint | PAINT, 32x24 sixteen-ink keyboard sketchpad | PS/2 mouse, brushes, SD image files |
| TesseraGrid | Firmware-resident; native graphics verified | Controls and long-duration qualification |
| System information | SYS, MEM, PSRAM | Graphical settings, storage and resource monitor |
| BASIC | Sample source only | HB BASIC interpreter, graphics and files |
| Clock | Planned | NTP, time zone, alarms |
| Address book | Planned | Local CSV contacts |
| Spreadsheet | Planned | Small cell grid, formula parser, CSV |
| Database | Planned | Bounded local records and indexes |
| Terminal | Planned | Authenticated remote protocols and serial tools |
| Audio player | Planned | WAV/PCM playback and volume control |
| Image viewer | Planned | Bounded BMP decoder, then other formats |
| Games | Planned | Reversi, Snake, Mines and other native games |
| Burrows desktop | Planned | Launcher, windows, menus, focus and clipping |
| SDK | Planned | Portable application interface and host tests |

New APPS suite is source-implemented, host-tested for its portable core, and firmware-built successfully in GitHub Actions (run 48237302439); physical hardware qualification is pending. No existing SD file is intentionally overwritten by Notes. A failed write can leave a partial new file; inspect it before retrying. Paint currently has no persistence. File previews are limited to 2 KiB text and 256 bytes hex. Filenames are limited to FAT 8.3 names in /VEGA/DATA. Notes is append-oriented with backspace on the current line, not a full editor.

## Resource and lifecycle design

- One foreground application owns the display and keyboard at a time; return to shell on exit.
- Keep essential tools in firmware and user files on SD; no app loading from SD until a versioned format and validation exist.
- Use explicit PSRAM allocations for application data. The notes buffer is 64 KiB; it is freed on exit. The Vega application allocator is PSRAM-only. Legacy driver allocations and VGA DMA remain internal by default.
- Preserve the mapped PSRAM heap; the other roughly 4 MiB is available through the experimental bank-switching API, pending hardware qualification.
- Measure internal/DMA free heap, largest blocks, display latency, file I/O, flash usage and repeated launch/exit stability.
- No unauthenticated remote control, no default network listeners, no SD formatting on mount failure.
- Maintain the known-good boot image and factory backup. Flash only with explicit approval.

## Qualification sequence

1. Build firmware and verify image size against the factory app partition.
2. On hardware, exercise APPS, arithmetic, calendar, bounded file previews, create a new disposable note, verify exact contents and refusal to overwrite, and PAINT controls.
3. Repeat launches and exits with MEM before/after. Test no SD and PSRAM allocation failure paths.
4. Test Wi-Fi, mouse and audio individually. Only then introduce desktop windowing, richer document tools, network services and SDK integration.

Existing TesseraGrid and green console behavior should remain unchanged.

## Burrows first prototype

BURROWS or STARTX opens a keyboard-driven graphical launcher that adapts to the actual drawable viewport (minimum 320x180). Paint likewise adapts its existing sketchpad layout (minimum 320x232). SYS and MEM report VGA signal and drawable dimensions separately. Tab/WASD selects an application, Enter or 1-6 launches it, and Esc returns to the shell. One foreground application at a time; graphical apps return to Burrows when closed, and text-only tiles wait for Esc before returning so their output stays readable. The selected tile is retained. Apps started at the shell return to the shell. This is not a window manager. Candidate return behavior requires physical retest.

REVERSI is a native two-player graphical board game, with legal-move hints, scores, passing and restart. The rule engine has host tests. Local console only; hardware testing pending.
