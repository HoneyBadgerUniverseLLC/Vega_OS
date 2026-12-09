# Vega memory architecture

The VGA32 has an ESP32-PICO-D4 rev 1.1 with 8 MiB physical PSRAM. The initial firmware was built before the PSRAM was identified. Internal RAM is scarce, especially with 640x480 VGA, the terminal and SD running.

| Tier | Use |
|---|---|
| Internal SRAM | Interrupt-safe driver state, task stacks, VGA scanout, DMA and hardware buffers |
| Mapped PSRAM (about 4 MiB minus bank window) | Native application buffers, editor documents, graphics models, eligible networking allocations |
| Banked PSRAM (about 4 MiB) | Future large document pages, RAM disk, application resources and caches; accessed through the SDK's 32 KiB mapping window |
| SD card | Durable user files, system assets and future application packages |
| Flash | Firmware and nonvolatile configuration |

AppBuffer is the first common Vega allocation interface. It owns zeroed, mapped PSRAM and releases it at scope exit; it never silently falls back to internal RAM. Notes now has a 64 KiB document buffer, Paint keeps its pixel model in PSRAM, and Wi-Fi scan results use the same service. Keep I/O staging buffers internal when a driver needs DMA. Do not pass bank-mapped pointers to drivers or retain them after unmapping.

The SDK's explicit capability allocation remains enabled. Do not globally redirect malloc/new or move driver globals or task stacks to PSRAM without auditing cache-disabled code and interrupt access. The existing FabGL display allocation is intentionally untouched. A missing PSRAM chip does not prevent the shell from booting; applications requiring it report allocation failure.

The network profile prefers PSRAM for eligible Wi-Fi/lwIP allocations and reduces fixed buffer counts. This favors functionality and memory headroom over maximum throughput. The preflight checks are provisional, and successful driver startup still needs physical qualification.

## Instrumentation

MEM now reports byte-addressable internal SRAM, DMA-capable heap, largest contiguous blocks, internal low-water mark, mapped and banked PSRAM. DMA is a subset of internal SRAM, not additive. Serial logs report the same heap metrics at application entry, SD mount, VGA setup, audio release, terminal setup, shell ready and Wi-Fi start/stop. Compare the deltas, not just total free RAM. No credentials are logged.

## Qualification and next steps

1. Capture the new boot log, compare per-stage SRAM usage, and exercise HEADER, CHIME, MEM, PSRAM TEST and HIMEM TEST with Wi-Fi off.
2. Exercise WIFI SCAN, a trusted WPA2 network, DHCP, then WIFI OFF. Measure memory before and after repeated cycles. Do not infer success from a build or from a boot log alone.
3. Repeat Paint, Notes and TesseraGrid with Wi-Fi on and off, checking allocation failures and recovery.
4. Audit terminal glyph storage and other FabGL data for safe migration to mapped PSRAM. Keep ISR/DMA buffers internal.
5. Once banked memory passes the physical test, implement a serialized bank-window storage service with explicit handles, bounds checks, mapping/unmapping and internal bounce buffers. Do not expose it as an ordinary malloc heap.
6. Use these tiers for Burrows window models and application data; keep visible VGA scanout and timing-critical resources under the driver.

This is a staged refactor, not a claim that all 8 MiB are directly addressable or that Wi-Fi is fixed.
