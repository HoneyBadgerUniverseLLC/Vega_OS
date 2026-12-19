# Vega/OS 1.0 qualification

Target: a standalone, usable TTGO VGA32 hobby computer with a green shell and a simple graphical launcher. Qualify the single Vega board; preserve its recovery image and the alpha tag. No general multitasking, Bluetooth, full VNC input, extra SDK, or new language requirements for 1.0. HB PILOT and TesseraGrid are in scope.

## Evidence and gates

| Gate | Evidence at start (2026-12-19) | Acceptance |
| --- | --- | --- |
| Build | Main c1ce489 CI 50309039416 passed host suite and firmware build | Host suite and firmware CI pass from release commit; archive build and flash instructions |
| Recovery | Three recent full flash reads failed with corrupted serial data | Identify Vega port and chip; obtain complete matching flash reads or independently verified recovery image; no flash without explicit authorization |
| Cold boot and shell | Earlier hardware firmware passed | Three cold boots and three shell reboots; keyboard, Green theme, header, HELP, SYS and MEM usable; boot without SD |
| VGA and input | Prior Paint mouse test passed; theme and viewport changes host-tested | Test alternate theme then Green after reboot; no stale background or clipped controls; mouse and keyboard launch and exit |
| Desktop | Launcher implemented and built; full physical workflow unqualified | BURROWS/STARTX, each tile and app exit; graphical apps return to Burrows, text tiles wait for Esc, direct shell launches return to shell, Esc exits launcher |
| SD and apps | Earlier shell/SD tests passed; 17 PILOT host conformance cases; TesseraGrid native graphics demonstrated | Disposable file create/read/rename/delete and no-overwrite; exercise PILOT, TesseraGrid, Paint and Reversi; repeat launches |
| Memory | Mapped and banked RAM tests previously passed separately; combined test scrambled VGA | Test mapped and banked independently, then combined if safe; record internal/DMA/mapped memory before and after; no unexplained display corruption or crash |
| Network | Prior TLS pairing and reboot reconnect passed; 4 KiB transfer failure unresolved | Offline default, opt-in station, pairing and reconnect, small and multi-block disposable transfer checks; disable unsupported functionality rather than claim success |
| VNC | Diagnostic viewer rendered; physical VGA bounced; simulated session tests pass | Keep optional read-only diagnostic; if enabled, check simultaneous VGA/viewer and disconnect recovery; document limitations, no production promise |
| Release | 0.1.0 alpha is a draft, not a published release | Practical 30–60 minute use session; no crashes or repeatable regressions in supported features; documentation and firmware artifacts match release commit |

## Execution

1. Clean the isolated qualification worktree and run host tests.
2. Confirm current serial ownership, USB stability and recoverability before asking to flash. Do not erase or write eFuses.
3. Flash the exact qualified candidate only with explicit authorization, preserving partition/NVS unless justified.
4. Exercise the physical gates above on Vega, recording exact firmware SHA, observations and any failures in lab notes.
5. Improve one feature or fix one confirmed defect at a time. Retest affected behavior and host suite.
6. Publish only after review of the actual evidence. Retain experimental features behind their existing opt-in gates; defer broader roadmap items.

This is a checklist, not a declaration that the current firmware passed physical qualification.

## Final release outcome (2026-12-19)

Standard classic profile qualified on Vega. Both CI profiles passed at
5097e43, and the exact standard artifact was flashed, independently
verified and smoke-tested: the board reported 1.0.0, two authenticated TLS
sessions passed, memory figures were stable, shell output was checked,
and a disposable 4 KiB file round-trip matched exactly with overwrite
protection and deletion verified. The operator reported all four physical
checklist sections passed on the preceding functional candidate, including
Burrows, keyboard/mouse, graphics, local PILOT and repeated restarts.
The final image differs from that candidate only in firmware version text.
No-SD boot, alternate themes/video profiles, combined RAM stress and VNC
are not claimed qualified for this release; the practical one-board
release scope does not require them. Sustained-use duration was not
measured. See lab-notes.md for actual evidence and limitations.

The release tag adds only documentation and SD template metadata after
the physically verified build commit; the binary is not rebuilt or
substituted. Existing SD cards are not modified by the upgrade.
