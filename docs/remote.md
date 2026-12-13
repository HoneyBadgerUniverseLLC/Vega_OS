# Vega remote console

The experimental next firmware uses TLS 1.2 with a 256-bit pre-shared
key and PSK-AES128-GCM-SHA256. There is no plaintext fallback on the
firmware. The same shell and native application protocol runs inside TLS.

## Pair once

USB pairing avoids manual key transcription. On the Mac with the board
connected, run `vega pair` (or `vega pair-usb`). At the physical VGA
console, type `REMOTE USB`. This arms a one-shot UART receiver for 60
seconds. The Mac generates a random 256-bit credential, sends it over
the attached USB cable only after the ready marker, and saves it in
macOS Keychain after Vega acknowledges the NVS write. No key is displayed
or placed in command arguments. The old ephemeral Keychain entry is
untouched; the TLS pairing uses a distinct service name.

Thereafter `vega` opens the encrypted console. A Keychain authorization
dialog may appear the first time the client accesses the new entry.
The board and Mac retain their credentials across reboots. The Mac
launcher uses the known local host and USB port (VEGA_HOST and
VEGA_USB_PORT can override them).

The USB cable must be physically trusted. The one-shot receiver is
available only after the local console command and is not exposed over
Wi-Fi. A failed save can be retried without typing a key. The serial
provisioning path is not itself encrypted, and the firmware NVS record
remains unencrypted at rest.

Physical-console commands:

- REMOTE: show service status.
- REMOTE USB: authorize one-time USB pairing.
- REMOTE OFF: stop the service and disable automatic restart.
- REMOTE ON: resume the existing pairing.
- REMOTE FORGET: revoke the saved pairing.
- REMOTE PAIR and REMOTE KEY: legacy manual pairing/display options.

The listener automatically restarts on the paired WPA2/WPA3 SSID after
boot and DHCP. Wi-Fi changes initiated at the console disable automatic
remote startup. TLS requires Python 3.13+ with OpenSSL PSK support.
The netcat transport carries TLS ciphertext.

## Commands

Examples: sys, ls -l /DATA, cat /SYSTEM/BOOT.TXT, calc 12*34, tessera,
paint. The Mac shows reconstructed application state, not the actual
VGA framebuffer. Q exits the graphical apps; NOTES uses Ctrl-S and Esc.
Ctrl-] disconnects the Mac during an application. A running app stays
available to the physical keyboard. Type exit to disconnect at the shell.

## Security and limits

This is a private-LAN research service, not SSH or an Internet service.
One client at a time, same subnet, station address, IPv4 TCP port 4627.
TLS authenticates both peers with the random shared key and provides
authenticated encryption. The inner protocol retains challenge and
sequence HMAC verification. The selected TLS 1.2 PSK suite does not
provide forward secrecy. No automatic plaintext fallback is allowed.

The Mac stores the key in Keychain. The board's persistent NVS record
is NOT encrypted at rest on this hardware configuration; physical flash
access can expose the key. Erasing an NVS record is not secure physical
erasure. Enabling hardware flash encryption involves a separate device
provisioning decision; this change does not write eFuses or alter the
partition table. Keep the board physically secure.

TLS buffers are configured to use external RAM; internal heap and
application stability still need hardware qualification. The listener
requires at least 12 KiB internal heap before starting, has a bounded
unauthenticated handshake timeout, and disconnects rather than blocks
on a slow writer. Socket reuse and errno diagnostics are included.

Remote commands execute on the foreground task; no remote Wi-Fi or
service administration, reboot, or memory stress tests. Native shell
writes are restricted to /DATA. See the experimental transfer commands below.

## Previous firmware (533fb12)

The older firmware uses REMOTE ON to generate an ephemeral key and
HMAC-authenticated but unencrypted TCP. The Mac client still supports
that firmware without --tls (launcher: vega legacy). It must not be mistaken for the new
encrypted transport. Upgrade and re-pair before using the TLS mode.

## Wire protocol

After TLS completes, server sends VEGA1 and a 32-digit hex challenge.
Each client line is a 64-digit hex HMAC, space, ASCII payload and LF.
MAC input is challenge:sequence:payload, sequence starts at zero.
Requests: RUN command, KEY two-digit hex, PING, STATE.
Replies: OK, ERR reason, DONE, PONG, BUSY, IDLE, O hex text,
F kind x y generation population hex state. DONE means returned, not
necessarily success. Use status to inspect a native shell command result.

## Experimental binary file transfers (development branch)

The Mac client and firmware implement bounded, TLS-only transfers:

```sh
vega --put ./HELLO.TXT HELLO.TXT
vega --get HELLO.TXT ./HELLO-COPY.TXT
```

Exit any interactive session first. Files are limited to 64 KiB and
FAT 8.3 names in /sd/VEGA/DATA; VGT-prefixed names are reserved for
upload staging. The receiver refuses to overwrite existing files.
Uploads are staged and committed only after the declared length is
received. Downloads use a temporary local file and publish without
overwriting. Disconnects and 30-second transfer inactivity abort
unfinished transfers; a power loss may leave an SD staging file.

Requests: PUT name size, DATA hex, COMMIT, GET name, NEXT, ABORT.
Replies: OK, SIZE bytes, DATA hex, END or ERR reason.
Chunks are limited to 64 bytes. The foreground shell is blocked while
a transfer owns storage; local REMOTE OFF cancels it.

Session cleanup: QUIT closes the authenticated connection, TCP
keepalive is enabled, and idle shell connections expire after five
minutes. Active application execution remains foreground-owned.
Single-client operation remains intentional.

Client tests passed; ESP32 compilation and physical transfer and
session recovery tests are pending. Do not treat this as verified
hardware functionality yet.
