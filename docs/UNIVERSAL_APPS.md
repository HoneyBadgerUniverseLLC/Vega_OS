# HB PILOT and TesseraGrid

HB PILOT is the native bounded programming environment (GPLv3).
Type PILOT at the console, enter source lines, and use /RUN, /LIST,
/NEW, /DROP, /ABORT or /QUIT. Source is RAM-only. A statements wait
for the next input line without blocking the console event loop.
Programs have 24 lines, 63 characters per line, two-digit arithmetic,
strings of 14 characters, and a 4096-instruction limit across waits.

The canonical shared engine is HB_PILOT b5ef0f7, ports/session.
The 17 portable conformance cases and session lifecycle tests run
with make test. TesseraGrid retains its independent MIT license.

On Vega, PILOT runs on the local VGA/keyboard console. Remote shell
commands do not enter or supply input to the local PILOT session.
TESSERA retains its existing graphics frontend. Escape exits PILOT.

Host tests, firmware CI, and the owner physical PILOT greeting and exit
check passed during 1.0.0 qualification. See the lab notes for evidence.
