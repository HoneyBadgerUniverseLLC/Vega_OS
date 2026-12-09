# Vega remote console

The experimental next firmware uses TLS 1.2 with a 256-bit pre-shared
key and PSK-AES128-GCM-SHA256. There is no plaintext fallback on the
firmware. The same shell and native application protocol runs inside TLS.

## Pair once

On the physical VGA console, while associated with a trusted WPA2/WPA3
network, type REMOTE PAIR. Vega generates a random key, saves it in NVS,
and displays it on the VGA screen. On the Mac, use the existing launcher:

    vega pair
    vega --tls

Enter the displayed key at the hidden Keychain password and confirmation
prompts. Do not put it in a command line or file. The launcher is not
switched to TLS by default until the physical board is upgraded and tested.
Without the launcher:

    python3 tools/vega_remote.py --transport nc --keychain --tls 192.168.1.184

Use the actual IP. TLS requires Python 3.13+ with OpenSSL PSK support.
The netcat transport works around a Python socket error seen on macOS;
it carries TLS ciphertext, not plaintext application data.

At Vega:

- REMOTE: show service status.
- REMOTE PAIR: create a new pairing, invalidating the old one.
- REMOTE KEY: display the saved key on the physical console.
- REMOTE OFF: stop the service and disable automatic restart.
- REMOTE ON: resume the existing pairing.
- REMOTE FORGET: revoke and erase the saved pairing from the active NVS record.

The service automatically starts on the paired WPA2/WPA3 SSID after boot
and DHCP. It stops if that association or address changes. It will retry
on the paired network only, provided it was left enabled. Wi-Fi changes
initiated at the physical console disable automatic remote startup.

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
writes are restricted to /DATA. Binary transfer remains separate work.

## Previous firmware (533fb12)

The older firmware uses REMOTE ON to generate an ephemeral key and
HMAC-authenticated but unencrypted TCP. The Mac client still supports
that firmware without --tls. It must not be mistaken for the new
encrypted transport. Upgrade and re-pair before using the TLS mode.

## Wire protocol

After TLS completes, server sends VEGA1 and a 32-digit hex challenge.
Each client line is a 64-digit hex HMAC, space, ASCII payload and LF.
MAC input is challenge:sequence:payload, sequence starts at zero.
Requests: RUN command, KEY two-digit hex, PING, STATE.
Replies: OK, ERR reason, DONE, PONG, BUSY, IDLE, O hex text,
F kind x y generation population hex state. DONE means returned, not
necessarily success. Use status to inspect a native shell command result.
