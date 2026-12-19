# Lab notes

- Target identified from PCB label; chip/flash/PSRAM not interrogated.
- Initial Mac check did not show an identifiable VGA32 USB serial device.
- FabGL2 2.0.0 requires ESP-IDF 6.1+.
- Firmware build and board tests pending.

- 2026-12-08: 8 SD payload files copied and SHA-256 verified on Mac. Host protocol tests passed. ESP-IDF not on PATH; no firmware or on-device tests yet.

- Physical board booted existing graphical audio demo. esptool detected ESP32-PICO-D4 revision 1.1, 4 MB flash. First CI build failed on obsolete FabGL DAC HAL calls; added ESP-IDF 6.1 compatibility patch. Backup at 460800 baud failed; retry at 115200 underway. No writes to board.

## First light — 2026-12-08

- ESP32-PICO-D4 revision 1.1, 4 MB flash confirmed via esptool.
- Factory flash read at 115200 baud: 4,194,304 bytes. SHA-256 recorded locally and esptool verified the backup against physical flash. Backup remains outside Git.
- GitHub Actions run 48223684070 successfully compiled commit bbc3e37 after the DAC HAL compatibility fix.
- Bootloader, partition table and 376,944-byte Vega/OS application flashed successfully with write verification.
- Physical monitor photographs confirm the Vega/OS 0.1.0-dev banner, VGA terminal, SD mount and command prompt. Keyboard commands HELP, DIR, VER, MEM and HELLO successfully exercised.
- First boot memory: 142,616 bytes free internal, 77,976 bytes free DMA (subset of internal), zero reported free PSRAM.
- Mouse, audio, Wi-Fi, Bluetooth and coprocessor functionality remain unqualified in Vega/OS.

## External RAM first light — 2026-12-08

ESP-IDF detected 8 MiB external PSRAM at 40 MHz, mapped 4 MiB into the heap, and passed its startup memory test. SD boot banner read successfully. Firmware `6bed198`; see [PSRAM qualification](psram.md). Interactive 3 MiB stress test passed in 2.934 seconds; buffer released and shell prompt returned. See the photograph in the README.

## TesseraGrid first light — 2026-12-08

Native firmware-resident TesseraGrid running on the physical VGA32 after PSRAM qualification. The photograph shows generation 88, population 297, Life, RUNNING, WRAP and speed 4. VGA graphics and simulation execution confirmed. Individual controls, return to shell and sustained stability remain to be tested. [Photograph](images/tesseragrid-first-light.webp).

## Native shell development — 2026-12-09

Host tests passed for path navigation, text commands, copy/move/remove, no-overwrite behavior and protected system paths. Firmware build and on-device testing pending.

## Splash timing — 2026-12-09

The user reported the graphical startup screen was visible only briefly on the physical monitor. Increased the post-chime display hold from 750 ms to 5000 ms at boot and in SPLASH. Physical verification pending.

## Compact boot header — 2026-12-09

Added a smaller version of the startup artwork above the normal shell, with a pixel-art badger, Vega wordmark, LLC branding and a divider. HEADER redraws the compact banner; SPLASH returns to it. Normal scrolling and clear commands remain unchanged. Firmware build and physical verification pending.

## Wi-Fi heap guard — 2026-12-09

Physical shell photo shows WIFI CONNECT first rejected key format, then refused startup due to the 64000-byte internal-heap guard. Chime generator now has scoped lifetime so its destructor releases audio DMA allocations; scan results allocated only while scanning, preferably in PSRAM. Guard retained and reports actual heap. Cause of low heap is not yet proven; validate before/after boot logs and WIFI SCAN on board.

## Memory architecture refactor — 2026-12-09

Added shared PSRAM-only application buffers, migrated Notes (64 KiB), Paint and Wi-Fi scan results, configured eligible Wi-Fi/lwIP PSRAM allocation and reduced fixed station buffers. Added staged heap logging and explicit internal/DMA admission checks. See [memory architecture](memory.md). Firmware and physical validation pending.

- Console palette and persistent station settings: host regression suite passed. Firmware and physical display/reconnect checks pending. Existing Wi-Fi settings were RAM-only; enter credentials once on the new firmware.

## 2026-12-09: native shell scripts

The 63b9761 build was flashed and booted on VGA32. Boot log confirms 8 MB PSRAM detection and memory test, SD mount, VGA, audio and shell readiness; the owner exercised the firmware and reported no functional problems so far, with console themes still needing refinement. Added native write/append, status, and bounded source scripts. Host regression tests cover creation, no-overwrite, protected paths, script failure and size limits. New script commands have not yet been exercised on the physical board.

## 2026-12-09: remote console

Added an opt-in WPA2/WPA3 LAN service, per-request challenge/HMAC authentication, a single foreground command dispatcher and Mac Python client. TesseraGrid and Paint export compact application state previews. Host tests cover client HMAC and socket framing; actual firmware build and board tests remain pending. The protocol does not encrypt or authenticate replies, and is not intended for untrusted networks.

## 2026-12-09 remote console

- Firmware 533fb12 flashed and booted on the physical VGA32. Both flash
  writes verified; PSRAM memory test, SD, VGA, audio and shell passed.
  Wi-Fi-started shell heap was 19,300 bytes internal, 4,146,036 bytes
  mapped PSRAM. Board responded at its LAN IP on TCP 4627.
- Mac Terminal's Python socket failed with errno 65, while netcat
  connected and received VEGA1. The optional netcat byte transport
  resolved the symptom without changing privacy settings.
- Physical operator confirmed authenticated remote console and
  TesseraGrid simultaneously visible on Mac (monochrome preview) and
  VGA (color). Mac launcher and Keychain option installed.
- TLS PSK client passed encrypted socketpair loopback using a synthetic
  test key. All host test suites passed. Firmware TLS and reboot
  persistence are experimental and not yet tested on hardware.
- Unfinished binary transfer edits preserved separately in a local
  patch; not part of the TLS firmware change.

### USB pairing and reboot persistence (2026-12-09)

Firmware 329763b, CI run 48415687354, flashed successfully to the TTGO VGA32 V1.4. Boot, PSRAM, SD, VGA, audio and Wi-Fi checks passed. Physical REMOTE USB authorization and Mac-generated pairing completed without manual key transcription. macOS Keychain required initial authorization. TLS SYS command succeeded. A subsequent USB-triggered reboot restored Wi-Fi and the TLS listener automatically; SYS succeeded using the saved pairing without further user interaction. Connected internal heap: 18,824 bytes free; mapped PSRAM: 4,119,144 bytes free. No partition or NVS erase performed. Board pairing remains unencrypted at rest; USB provisioning requires a trusted physical cable.

### Vega diagnostic profile — 2026-12-09

Firmware d738640, CI 48424546516, 1196560-byte application. The original
attached board (MAC ending CB:88) is the board now designated Vega.
A second board was considered but was not qualified and is out of scope. Verified rollback app
and bootloader against flash before writing; both new image hashes
verified. No partition-table or NVS erase. Boot, 8 MiB PSRAM detection,
startup RAM test, VGA initialization, SD mount and shell passed.
Existing TLS pairing authenticated after startup; DIAG reported 4128 KiB
free banked RAM. A 540-byte binary upload/download matched exactly,
and duplicate upload was refused. A subsequent 4096-byte upload
succeeded, but download and reconnect attempts failed. Serial monitor
opening coincided with a reboot; subsequent TLS DIAG and listing worked.
Cause of disconnect not established. Do not promote this build as golden.
Local-only DIAG RAM/HEAP/SD remain to be exercised at the physical console.

### Vega follow-up (2026-12-09)

Physical console report: mapped PSRAM, banked PSRAM, heap integrity and
SD read/write all passed. The VGA display became scrambled during the
combined RAM test. The failing phase and cause have not been established.
DIAG MAPPED and DIAG BANKED now allow independent reproduction.

The remote client now sends QUIT after completed one-shot operations and
waits briefly for the peer to close. Transfer replies retain their
buffer across nonblocking TLS write retries, with a ten-second deadline.
UART warnings report TLS handshake, read and write failures without
logging credentials or payloads. These changes address plausible
failure paths, not a confirmed root cause. Hardware retest is pending.

### Vega workstation shell — 2026-12-10

Firmware e8b295b (CI 48552964996, 1209680-byte application) flashed to Vega; prior application and bootloader verified against flash and saved locally. Partition table and NVS untouched. Flash hashes verified. Authenticated TLS reconnected; SD mounted. Remote physical-board tests passed for write/append, sort, pipelines, create-only redirection and refusal to overwrite, session variables, mkdir/cp, find/tree, checksum, and cleanup of all test files. Owner confirmed console operation. Mapped PSRAM approximately 4.12 MB free, internal SRAM 17,808 bytes free at initial SYS. Extended stability, VGA appearance during memory stress, and remaining utilities require qualification. No other board was modified.


### 2026-12-10: drawable viewport

Physical operator reports PAINT and BURROWS refuse with the 640x480
minimum while TesseraGrid renders correctly. FabGL may reduce the viewport
height to fit internal memory while retaining the requested VGA timing.
Added actual signal/canvas reporting to SYS and MEM and viewport-aware
layout for Paint and Burrows. Paint remains the 32x24 sketchpad; controls
and remote frame format unchanged. Hardware retest required. Reversi
still has the same hardcoded minimum and needs separate qualification.
800x600 timing is supported by FabGL; full viewport capacity is unproven.
No mode change or flash performed.

Host make test passed, including geometry bounds at 40 viewport sizes.
Firmware compilation and physical retest remain pending; local ESP-IDF
6.1 toolchain/container image is not installed.

### VGA profiles
Default VGA Classic retains the known 640x480 timing and 16-color controller.
Burrows uses gray panels, dark blue selection and teal background. Paint
accepts sixteen ink values, with matching Mac client preview. Build-time
experimental 8-, 4- and 2-color controllers are separate selections;
no live controller switching, no flash or NVS change. Host and firmware
verification results must be recorded separately.

### Sinclair terminal redraw
Operator reports switching to Sinclair leaves old background until scrolling.
Theme changes now drain queued drawing, reset attributes and scrolling region,
apply the new default colors, and use the FabGL native full canvas/glyph-map
clear before printing the next prompt. Sinclair uses black on bright white.
CLS uses the same theme-aware clear. Actual board behavior is not yet tested.

Host regression suite passed, including sixteen-ink remote preview.
ESP-IDF firmware build and physical validation remain pending.


### PS/2 mouse and Bluetooth lab
Added dual PS/2 initialization, mouse presence reporting, bounded pointer
coordinates, desktop click selection and Paint pointer drawing. Optional
NimBLE profile provides local-only opt-in passive discovery with a
provisional heap guard, not paired HID or Classic support. Host tests
cover pointer bounds and hit testing; firmware and hardware checks pending.

## 2026-12-10: VGA Classic physical check
Firmware 6f2ef19: operator confirmed Paint draws with PS/2 mouse and
palette clicks work. Reversi still refused with the old 640x480 check.
Replaced the fixed geometry with a bounded board and side panel derived
from actual canvas size; added mouse placement and host geometry tests.
Reversi still needs target compilation and physical qualification.

### Green default and Sinclair full-canvas repaint
Green is the factory fallback; existing valid NVS theme IDs are preserved.
THEME DEFAULT selects and saves Green. The full-screen theme clear now hides
the cursor, clears terminal glyph cells, fills the full drawable canvas with
the selected background, then restores the requested cursor state. This also
covers unoccupied pixel margins. The host suite passed, including validation
of every possible saved theme byte. ESP32 build and physical color, redraw,
scroll, app-return and reboot qualification are pending.

### Follow-up: terminal paint state ownership
Operator's photo after flashing 4ddf45a shows cyan text on white character
cells over a dark background, including the boot header. The pinned FabGL2
2.0.0 source uses shared display paint state, and Terminal::clear dispatches
to a character-region erase rather than int_clear. The boot header left
its own pen and brush active. The header now restores the terminal palette;
FabGL's clear command calls int_clear with the terminal background, and
its draw, erase and vertical scroll paths explicitly select terminal colors.
Green is selected at every boot; alternate themes are session-only. No NVS
erase is needed. The pinned-source patch was checked for applicability and
idempotence. Host tests passed; firmware CI and physical rendering/scroll
qualification remain pending. Do not promote to production Vega yet.

## 2026-12-19: single-device 1.0 qualification

Vega is the single attached board. Standard and diagnostic images are
profiles for that board, not separate systems. The prior Aider test-header
edit was reverted to the baseline; full Mac host suite passed. The 64 KiB
read-only flash samples at 57600 baud matched byte-for-byte after three
previous full backup failures. The full backup and independent verification
are in progress; no new firmware has been flashed.

### 2026-12-19: Vega qualification on physical hardware

Full 4 MiB backup independently verified at 57600 baud. Standard and
diagnostic CI passed for 484553a. Standard application alone was flashed
and its digest verified; existing partition table, bootloader and NVS
unchanged. Owner confirmed shell boot and supplied photos of Burrows and
TesseraGrid running (Life, generation 43). Owner reported closing an app
launched from Burrows returned to the shell; the return path is corrected
in the next candidate and requires physical retest. Remote SYS attempt
after flash failed (TLS peer disconnected); not counted as a pass.

### Vega physical qualification: Burrows and remote listener

Standard and diagnostic CI passed da9f734. Standard application was
flashed and independently verified; owner confirmed TesseraGrid returns
to Burrows on Q. Reconnect to the identified Vega LAN address failed,
including after Wi-Fi association and DHCP. UART boot capture showed
12644 bytes internal at shell readiness, prior to association. Owner
confirmed REMOTE reports paired but listener off, and REMOTE ON reports
insufficient internal heap. The 12288-byte TLS admission guard is retained.
The next candidate reduces static Wi-Fi TX buffers from eight to four
(approximately 6 KiB potential recovery), retaining six RX buffers
and the RX window. Status now reports the free internal heap and TLS
startup threshold. Actual memory recovery and TLS reconnect must be
verified on Vega; no security fallback is introduced.

### 2026-12-19: TLS and SD acceptance on 85e73c3

Standard CI 50532773613 and diagnostic CI 50532775927 passed at
85e73c3c84e75fdb9c6c3635a9233a34bab00c36. With owner approval,
the standard CI application (1,239,728 bytes) alone was written at
0x10000 and independently verified; no bootloader, partition table,
NVS or SD erase. The verified 4 MiB recovery backup is retained outside
Git. Physical TLS PSK-AES128-GCM-SHA256 authenticated using the existing
pairing; two initial connections and five subsequent reconnects passed.
SYS/MEM reported 18,620 free internal bytes, 14,336 largest and 14,392
low-water; those three numbers stayed identical across all five repeats.
The repeated hostname, calculator, calendar, SD listing and version
checks passed 25/25. SD mounted and Wi-Fi associated. Disposable 31-byte
and 4,096-byte uploads/downloads matched byte-for-byte; both refused
overwrite, verified rename, and verified deletion. No owner data was
overwritten. Logs and image are retained in the private qualification
directory on the Mac Studio. The physical shell reported 0.1.0-next;
this is still a candidate, not 1.0.0.

Remaining physical gates: all six Burrows tiles and return paths on this
candidate, local PILOT, keyboard/mouse, theme and reboot/boot without SD,
memory/display interaction, and practical sustained use. Read-only VNC
remains diagnostic and has not been qualified on this standard image.

Post-flash Mac host regression suite (`make test`) also passed, including
Burrows lifecycle, Reversi, 512 Life stripe comparisons and VNC host stubs.

### Owner physical acceptance of 85e73c3

Owner reported all four requested physical checklist sections passed:
all six Burrows tiles and return paths; Paint keyboard/mouse, Reversi,
TesseraGrid pause/resume and direct shell exit; local HB PILOT greeting
and exit; three restarts with display, keyboard, SD and prompt working,
and normal-use stability. This is owner-reported evidence, not a remote
observation of each interaction. Duration of normal-use session was not
specified. The next candidate changes displayed version text to 1.0.0;
exact final release image still requires CI and flash verification.
Boot without SD, alternate theme, and combined memory stress were not
part of that checklist and are not claimed as passes. VNC remains an
optional diagnostic feature outside standard firmware acceptance.

### 2026-12-19: Final 1.0.0 image acceptance on 5097e43

Standard CI 50536394477 and diagnostic CI 50536396960 passed on
5097e43a11aa0ee56e143a2ca9c3eb0187b091d4. Owner explicitly authorized
the final version-numbered application flash. Recovery backup checksum,
board identity, flash geometry and unchanged partition table were checked.
The 1,239,696-byte standard application was written alone at 0x10000
and independently verified against the CI artifact. After reboot,
two authenticated TLS PSK-AES128-GCM-SHA256 sessions reported
Vega/OS 1.0.0. Both passed version, uname, hostname, calculator, calendar,
SD listing and application listing checks. Free internal heap remained
18,620 bytes, largest 14,336, low-water 14,392. A disposable 4,096-byte
upload/download matched exactly; duplicate upload was refused and
deletion verified. Prior owner-reported physical acceptance covered the
functionally unchanged pre-version candidate. Standard classic profile
is ready for a hobby release on Vega; VNC/alternate video remain
experimental, no-SD and combined RAM stress are not claimed passed.
No tag or public release created. Exact artifacts and logs retained
privately on Mac Studio.

### 2026-12-19: 1.1 development start

Isolated development/1.1 worktree from v1.0.0. First increment adds local
PILOT .PIL save/load: 8.3 names, exclusive create, staged bounded source
validation, LF/CRLF support, input-wait exclusion and no remote entry.
Host full regression suite passed including round-trip execution, refusal
to overwrite, malformed/oversize input preserving the current program,
full 24 × 63-character source, empty files and waiting-session refusal.
No hardware flashed; standard and diagnostic target CI still pending.
