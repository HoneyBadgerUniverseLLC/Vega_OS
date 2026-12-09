# Vega remote console

This is the first remote-control interface for Vega/OS. A Mac or other
Python 3 computer can use the shell, launch native applications, and send
keyboard input while the application runs on the physical VGA32 board.

## Connect

1. Connect Vega to a trusted WPA2/WPA3 Wi-Fi network. Type IP on Vega
   to obtain its address.
2. At the physical console type REMOTE ON. A random 64-digit hex session
   key is shown on the VGA display. The service is off by default.
3. From the Mac, run:

       cd ~/VegaOS
       python3 tools/vega_remote.py 192.168.1.184

   Substitute the actual IP, then enter the session key at the hidden
   prompt. Do not put the key in a command line or file.
4. Type native commands at the Mac prompt, for example:

       sys
       ls -l /DATA
       cat /SYSTEM/BOOT.TXT
       calc 12*34
       tessera
       paint

   For TesseraGrid and Paint, the Mac terminal displays a compact preview
   of application state and forwards keystrokes to Vega. Q exits these
   apps. NOTES supports Ctrl-S and Escape. Ctrl-] disconnects the Mac
   client; a running app remains available to the physical keyboard.

If direct Python sockets on macOS report Errno 65 while netcat connects,
and Local Network access is enabled, try the macOS netcat transport:

    python3 tools/vega_remote.py --transport nc 192.168.1.184

This uses the same session key and request authentication. It does not
change system settings. The exact cause of the Python socket error
observed on the development Mac remains unconfirmed.

Type exit at the Mac shell to disconnect. Type REMOTE OFF at Vega to
revoke the session key and close the service. Reboot or a change of
station network also disables the service. Wi-Fi setup and remote
administration remain physical-console operations.

## Implementation and limits

One client at a time, IPv4 TCP 4627, bound to the station address and
restricted to its subnet. Each connection receives a random 128-bit
challenge. The client authenticates each request with HMAC-SHA256 over
challenge, sequence number and request. The 256-bit session key is
random, ephemeral and not written to NVS. An unauthenticated idle
connection is closed after ten seconds. No password or key is sent in
a request. A request can run only on the foreground console task; no
second task takes ownership of VGA, the SD card or the application.

This is not SSH or TLS: replies, commands and file contents are visible
to a network observer and replies are not authenticated. Use a trusted
private LAN only; do not forward the port or run on WEP or open Wi-Fi.
The service requires 12 KiB free internal memory before starting.
Nonblocking socket writes can disconnect a slow client instead of
blocking the console. The remote command allowlist excludes Wi-Fi
configuration, memory stress tests, reboot and service administration.
Native shell writes remain restricted to /DATA. Local apps cannot be
controlled remotely unless launched through the remote session.

The terminal preview is reconstructed from application state, not a
pixel-exact framebuffer. TesseraGrid previews are sampled at most four
times per second on redraw; Paint sends its pixel grid at the same rate.
Full desktop mirroring, mouse support, binary file transfer, encrypted
transport, automatic discovery and independent remote sessions are
future work. No Internet-facing service is intended.

Wire protocol: server sends VEGA1 followed by a space and the 32-digit
hex challenge. Each client line is a 64-digit hex MAC, space, ASCII
payload and LF. MAC input is challenge:sequence:payload (sequence starts
at zero). Payloads: RUN command, KEY two-digit hex, PING, STATE.
Responses: OK, ERR reason, DONE, PONG, BUSY, IDLE, O hex text, or
F kind x y generation population hex state. DONE means execution
returned, not that the invoked command succeeded. Use status to inspect
the last native shell command result.

Mac client framing and HMAC construction are host-tested. The firmware
build, memory usage, security behavior and physical application input
must be qualified on the VGA32 before the service is considered stable.
