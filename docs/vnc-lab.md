# Vega II VNC lab

Experimental diagnostic profile only. The ESP32 implements RFB 3.8 and
reads the real VGA viewport, one scanline at a time. Pixel buffers reside
in mapped PSRAM. A Mac loopback bridge relays RFB through the existing
paired TLS/HMAC service on port 4627; no plaintext VNC listener on Vega.
RFB None is used only inside this encrypted transport. The local listener
is single-use, bound to 127.0.0.1; run it only on a trusted local Mac.
Do not expose or forward that local port. The current pairing has existing
remote administrative permissions, not a separate viewer credential.

On a qualified diagnostic build, start the bridge in a local Terminal:

    vega --vnc 5905

Connect TigerVNC Viewer to `127.0.0.1::5905`, allowing None security on
that loopback connection only. Use Raw encoding and view-only mode; disable
clipboard and extensions if necessary. Close the bridge after use. The
server supports one viewer and accepts only RFB 3.8. Key and pointer events
are ignored; unsupported messages close the session. Updates are full
requested rectangles, not changed-tile tracking. Idle sessions time out.
The physical VGA mode still runs; actual headless boot and visual tearing,
performance, TLS memory headroom, and TigerVNC compatibility need testing.

Host tests cover pixel formats, bounds, handshake, partial reads/writes,
raw rectangle bytes and timeout using a simulated display/transport.
Do not promote to production until hardware and viewer qualification.
