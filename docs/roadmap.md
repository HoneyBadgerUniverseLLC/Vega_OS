# Vega/OS galaxy

Vega is a standalone personal computer first and a coprocessor second. Boot without an SD card, preserve the green terminal, keep essential applications in flash, and use SD for user files. No host computer is required for ordinary operation.

| Milestone | Scope | Qualification |
|---|---|---|
| 0.1 | VGA shell, keyboard, SD, TesseraGrid | Shell, SD, TesseraGrid native graphics and simulation verified on physical VGA32 |
| 0.2 | Wi-Fi station, system control, memory diagnostics | 8 MiB PSRAM detected, 4 MiB mapped, 3 MiB stress test passed; Wi-Fi qualification pending |
| 0.3 | Native application suite, PS/2 mouse, audio, control panel | Measure VGA/DMA heap and safe speaker output; no pin changes without board review |
| 0.4 | HB BASIC and local files | Firmware interpreter with SD source, bounded memory and graphics/sound bindings |
| 0.5 | Burrows desktop | Mouse-driven applications, shared display and input ownership |
| 0.6 | HB Link and SDK | Versioned protocol, authenticated services, Time Warp Studio integration |
| 0.7 | Bluetooth | Separate feature gate for Classic/BLE; memory and radio coexistence tests |
| 1.0 | Standalone system | Recovery, regression tests, reproducible builds, documented hardware limits |

Networking is off by default. No public control listeners or passwords in source, logs or SD files. Initial Wi-Fi keys are entered without echo and kept in volatile driver storage only. WEP is explicitly opt-in for isolated legacy networks. Bluetooth, audio and other optional services must be independently enabled and measured. A second board is optional and may serve as a separate regression/research unit.

See [application suite and architecture](applications.md) for the native tools and longer-term productivity and desktop scope.

Track internal/DMA heap, largest free blocks, flash size, frame rate and stability for each milestone. Prefer cooperative application lifecycles and measured capabilities to claims of general multitasking. Keep research prototypes separate from the stable system.
