# Development instructions

Treat Vega/OS as a hardware research project. Make small, reproducible changes; record actual test results in docs/lab-notes.md. Use a plain hobbyist tone.

1. Resolve ESP-IDF 6.1+ and FabGL2 2.0.0; compile the initial firmware and record versions and image sizes.
2. Identify the attached board and exact port; back up its existing firmware before requesting authorization to flash. No erase, flash or eFuse writes without explicit approval.
3. Exercise VGA, keyboard, mouse, audio, SD and Wi-Fi separately, measuring heap, DMA-capable memory, PSRAM and stability.
4. Build a standalone shell and a transport-independent peripheral service. Validate GPIO assignment against the actual revision; keep debug UART separate; beware SD and strapping pin conflicts.
5. Implement versioned bounded requests, clipping, input events, timeouts and backpressure. Never expose unauthenticated control over Wi-Fi.
6. Investigate HB BASIC, TesseraGrid, HB Link and Time Warp Studio integration after hardware qualification.

Keep credentials, proprietary ROMs and flash backups outside Git. Preserve upstream license notices. Run make test and idf.py build where available; never imply hardware tests passed when they did not.
