# Exploration roadmap

| Stage | Goal | Exit criteria |
|---|---|---|
| 0 | Toolchain and inventory | Reproducible build, chip/flash/PSRAM inventory, verified backup |
| 1 | Native boot | VGA splash, serial diagnostics, measured memory |
| 2 | Peripherals | VGA modes, PS/2, audio, SD and Wi-Fi individually tested |
| 3 | Standalone | Interactive shell, file manager and graphical desktop experiments |
| 4 | Coprocessor | Pico exchanges drawing commands and receives input events |
| 5 | Applications | HB BASIC, TesseraGrid, terminal and retro-emulation experiments |
| 6 | Integration | HB Link and Time Warp Studio SDK |
| 7 | Limits | Concurrent subsystem stress, latency, frame rate, recovery |

Measure free internal/DMA heap and PSRAM at each video mode. Compare text and command-driven graphics versus frame streaming. Benchmark sprites, windows, audio voices, storage throughput, Wi-Fi latency and application memory. Explore interpreted applications before assuming native executable loading or process isolation. Investigate network versus UART transport and SD coexistence.

One board is sufficient. A second board, if available, can serve as a separate experimental or regression unit.
