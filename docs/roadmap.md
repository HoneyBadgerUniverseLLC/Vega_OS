# Vega/OS roadmap

Vega is a standalone personal computer on one TTGO VGA32 board. Boot without an SD card, preserve the green terminal, keep essential applications in flash, and use SD for user files. No host computer is required for ordinary operation.

| Milestone | Scope | Qualification |
|---|---|---|
| 0.1 | VGA shell, keyboard, SD, TesseraGrid | Shell, SD, TesseraGrid native graphics and simulation verified on physical VGA32 |
| 0.2 | Wi-Fi station, system control, memory diagnostics | 8 MiB PSRAM detected, 4 MiB mapped, 3 MiB stress test passed; Wi-Fi station and persistent TLS remote connection tested |
| 0.3 | Native application suite, PS/2 mouse, audio, control panel | Measure VGA/DMA heap and safe speaker output; no pin changes without board review |
| 0.4 | HB BASIC and local files | Firmware interpreter with SD source, bounded memory and graphics/sound bindings |
| 0.5 | Burrows desktop | Mouse-driven applications, shared display and input ownership |
| 0.6 | HB Link and SDK | Versioned protocol, authenticated services, Time Warp Studio integration |
| 0.7 | Bluetooth | Separate feature gate for Classic/BLE; memory and radio coexistence tests |
| 1.0 | Standalone system | Recovery, regression tests, reproducible builds, documented hardware limits |

Networking is off by default. No public control listeners or passwords in source, logs or SD files. Wi-Fi keys are entered without echo and saved in unencrypted NVS for station reconnect. The remote credential is separate and persists in NVS after explicit physical pairing; the Mac stores its copy in Keychain. Neither Wi-Fi nor remote credentials are encrypted at rest on Vega. WEP is explicitly opt-in for isolated legacy networks. Bluetooth, audio and other optional services must be independently enabled and measured.

See [application suite and architecture](applications.md) for the native tools and longer-term productivity and desktop scope.

Track internal/DMA heap, largest free blocks, flash size, frame rate and stability for each milestone. Prefer cooperative application lifecycles and measured capabilities to claims of general multitasking. Keep research prototypes separate from the stable system.

## After first light

- 0.2: qualify HIMEM separately from mapped PSRAM; measure both cores,
  internal/DMA heap, banked throughput and Wi-Fi. Consider a volatile RAM
  disk only after bank isolation and repeated tests pass.
- 0.3: finish mouse, audio, and existing app qualification. Add a bounded
  editor with safe file replacement and an image viewer.
- 0.4: HB BASIC with an on-device editor, graphics and local files. Explore
  a portable bytecode format separately from native firmware.
- 0.5: Burrows desktop: focus, clipping, menus, file manager and clipboard.
  Keep the original green shell. Start with one foreground app.
- 0.6: versioned SDK, validated SD application packages and HB Link
  graphics/input services; integrate with Time Warp Studio.
- 0.7: investigate Bluetooth and multimedia, independently gated.
- 0.8: expand local productivity tools (spreadsheet, records, planner,
  terminal) and game SDK (tiles, sprites, audio); explore original arcade
  games, including a space shooter and Reversi.
- 0.9: measure throughput, stability, image size and resource budgets.
- 1.0: recovery and reproducible standalone release.

Build in small steps; do not trade the working VGA console for unqualified
features. Native code loading, general multitasking, and full web/email
clients are research items, not release promises.

## Burrows desktop

Burrows is the name of the planned Vega/OS graphical desktop, shared in spirit with Mellivora/OS. The native Unix-like shell remains available independently. First milestones: PS/2 mouse qualification, pointer, launcher, then window and application lifecycle management.

## Remote console

The Mac remote console uses persistent TLS pairing and shares the physical foreground application lifecycle, with authenticated requests and application state previews. USB pairing and reboot reconnection have passed hardware tests. See [remote console](remote.md). Single-client recovery and file transfers are next.

## Single-device qualification

Vega is the only board used for this project. Standard and optional diagnostic
firmware are build profiles for the same board, not separate products.
Preserve a verified recovery image on the Mac Studio, and do not flash
without authorization. Keep the stable system standalone.

The [1.0 qualification checklist](QUALIFICATION_1_0.md) defines the practical
release gates. HB BASIC, expanded application suites, Bluetooth and SDK work
are optional future enhancements, not prerequisites for 1.0.

[Diagnostic profile](diagnostics.md).

## 1.1 — usable standalone desktop

Develop on development/1.1; keep 1.0.0 and the physical Vega stable until
an independently built candidate is approved for flashing. No new board.

| Increment | Target | Acceptance |
|---|---|---|
| 1 | PILOT source persistence | Save new .PIL, load valid source without truncating existing program on failure, verify old session conformance |
| 2 | Shared bounded file storage and editor | Safe open, edit, save-as, explicit replacement design and failure recovery; no silent overwrites |
| 3 | Paint and TesseraGrid persistence | Versioned bounded formats; exact model round-trip; reject corrupt data before changing active model |
| 4 | Burrows file manager and settings | Keyboard and mouse navigation, preview, copy/rename, explicit delete; local foreground lifecycle intact |
| 5 | Banked RAM service | Preserved data across bank switching, measured internal heap/DMA, no display corruption; RAM disk only if qualified |
| 6 | Release testing | Host and standard/diagnostic firmware CI, physically exercise affected features on Vega, preserve backup and TLS regression |

VNC remains optional diagnostic work. Full multitasking, new platforms,
Bluetooth and web browsing are outside the 1.1 target. The first feature
is development only until actual target CI and physical tests pass.
