# TesseraGrid for Vega/OS

MIT-licensed portable simulation engine from TesseraGrid_PicoOS commit cec89a50cd04c2e4dcbfa72ef8f23674849d4e52. The portable application is MIT; the Vega/OS graphics adapter is GPL-3.0-only. The combined firmware is GPL-3.0-only.

Run `TESSERA` from the Vega shell. 64x64 grid, Life/HighLife/Seeds, random soup, glider, pause, step, editing, wrap and speed controls. Q returns to the shell. Native graphics and simulation confirmed on physical VGA32 hardware on December 8, 2026. The [first-light photograph](../../docs/images/tesseragrid-first-light.webp) shows generation 88, population 297, Life rule, wrap enabled and speed 4. Individual controls and extended stability are not yet qualified.

## TesseraGrid reference profile — Operation: Tessera Refined

The desktop Rust TesseraGrid is the behavioral reference. This embedded port shares the canonical Pico/OS 64×64 packed engine and independent binary test suite. T toggles an opt-in stop on repeat, retaining four previous generations in 2,072 bytes of dedicated tracker storage. It compares whole boards exactly first, then searches ±1 cell per axis for wrap motion; results show period and signed shift. Board edits, clear, new pattern, random, rule and boundary changes reset the detector. A missed repeat does not establish nonperiodicity. Host tests do not replace firmware build, heap measurements or physical VGA32 acceptance.
