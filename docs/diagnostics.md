# Vega II diagnostic firmware

Vega II is the independent development board, not Vega/OS Deluxe.
The diagnostic profile is built from the same source as Vega/OS, with
the experimental file transfer and session management code enabled.

Build using ESP-IDF 6.1:

    idf.py -DVEGA_DIAGNOSTIC=ON reconfigure
    python3 tools/patch_fabgl.py
    idf.py build

The ESP32 firmware workflow accepts profile=diagnostic and produces
the distinct vega-ii-diagnostic-firmware artifact. The standard profile
is the default. No special partitions or eFuse changes are required.

## Console

The splash, boot header and prompt identify Vega II. The Wi-Fi station
hostname is vega-02; its actual DHCP address must be determined.
Use its own SD card and USB pairing. Never copy Vega I's NVS or keys.

| Command | Check |
| --- | --- |
| DIAG | Chip, flash size, MAC, reset reason, uptime, heap, PSRAM, SD and Wi-Fi |
| DIAG RAM | Mapped and banked PSRAM pattern tests |
| DIAG MAPPED | Mapped PSRAM only |
| DIAG BANKED | Banked PSRAM only |
| DIAG HEAP | Heap integrity check |
| DIAG SD | Create a new 4 KiB test file, verify its contents and remove it |
| DIAG HELP | Test menu |
| HEADER / HELP / CHIME | Manual VGA, keyboard and audio checks |

Only the physical console can initiate diagnostic stress tests.
DIAG STATUS is also available over authenticated remote access.
SD testing never formats the card or overwrites an existing file;
a power loss can leave a temporary DGxxxxxx.TMP file. The SD card
must already have a VEGA/DATA directory.

## Qualification order

1. Vega II is the original attached development board. Identify Vega I
   independently and back up its firmware before requesting flash authorization.
2. Keep the diagnostic firmware on Vega II with its own FAT32 SD card.
3. Record DIAG output and verify mapped and banked memory.
4. Run DIAG HEAP and DIAG SD; inspect keyboard, VGA and audio manually.
5. Configure Wi-Fi and pair with a distinct Keychain item. Test reboot
   persistence and file transfers, including abort and overwrite rejection.
6. Compare results with Vega I before promoting any firmware.

Do not use the Vega I flash command or credentials for Vega II.
The diagnostic profile is a development build; hardware qualification
is pending.

If VGA corruption occurs during DIAG RAM, run DIAG MAPPED and DIAG BANKED
separately and record which triggers it. HEADER can redraw the console
header afterward. The cause is not yet established.
