# HB PILOT and TesseraGrid

HB PILOT is the native bounded programming environment (GPLv3).
Type PILOT at the console, enter source lines, and use /RUN, /LIST,
/NEW, /DROP, /ABORT or /QUIT. Source is RAM-only in 1.0.0. In 1.1 development, /SAVE NAME.PIL creates a new SD source file and /LOAD NAME.PIL restores it. A statements wait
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

### 1.1 development: PILOT files

Use an 8.3 filename ending in .PIL under /DATA. For example:

    PILOT
    T:HELLO FROM VEGA
    E:
    /SAVE HELLO.PIL
    /NEW
    /LOAD HELLO.PIL
    /RUN
    /QUIT

/SAVE creates only a new file; it never overwrites. A successful /LOAD
replaces the in-memory program, but absent, corrupt or oversized source
leaves it intact. Files are plain printable ASCII with LF or CRLF line
endings, at most 24 nonempty lines and 63 characters per line. Blank
lines are ignored. The commands are local only, available while the
program is not waiting for input. /HELP shows the new commands. Backup
important files. A failed write attempts to remove the incomplete new file;
power-loss atomicity is not claimed. Physical SD testing remains pending.
