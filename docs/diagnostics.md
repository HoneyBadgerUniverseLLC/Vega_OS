# Vega diagnostic firmware

Vega is one physical board. The optional diagnostic profile is built from
the same source as the standard Vega/OS firmware, with
the experimental file transfer and session management code enabled.

Build using ESP-IDF 6.1:

    idf.py -DVEGA_DIAGNOSTIC=ON reconfigure
    python3 tools/patch_fabgl.py
    idf.py build

The ESP32 firmware workflow accepts profile=diagnostic and produces
the distinct vega-diagnostic-firmware artifact. The standard profile
is the default. No special partitions or eFuse changes are required.

## Console

Both profiles identify the system as Vega. The Wi-Fi station hostname is
vega; determine its actual DHCP address. Preserve the existing SD card,
NVS and USB pairing when switching profiles.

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

1. Identify Vega and back up its firmware before requesting flash authorization.
2. Use the diagnostic profile temporarily on Vega with its existing FAT32 SD card.
3. Record DIAG output and verify mapped and banked memory.
4. Run DIAG HEAP and DIAG SD; inspect keyboard, VGA and audio manually.
5. Configure Wi-Fi and pair using the existing Vega Keychain workflow. Test reboot
   persistence and file transfers, including abort and overwrite rejection.
6. Return to the standard profile and confirm the supported features on Vega.

Use verified recovery files for this exact board.
The diagnostic profile is a development build; hardware qualification
is pending.

If VGA corruption occurs during DIAG RAM, run DIAG MAPPED and DIAG BANKED
separately and record which triggers it. HEADER can redraw the console
header afterward. The cause is not yet established.
