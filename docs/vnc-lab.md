# Vega II VNC lab

Experimental diagnostic profile only. The ESP32 implements RFB 3.8 and
reads the real VGA viewport in bounded scanline slices. Pixel buffers and
a one-byte-per-pixel viewer cache reside in mapped PSRAM. A Mac loopback bridge relays RFB through the existing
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
are ignored; unsupported messages close the session. Full requests send the
requested area; incremental requests send the bounding rectangle of changed
pixels or an empty update if unchanged. Partial requests retain independent
pixel validity; format changes invalidate the cache. Capture is limited to
four scanlines per 10 ms, with a 500 ms minimum interval after each update.
TLS writes are limited to 512 bytes per 10 ms (about 50 KiB/s before
overhead). This is a conservative diagnostic policy, not a guaranteed frame
rate. Large updates take longer. Idle sessions time out.
The physical VGA mode still runs; actual headless boot and visual tearing,
performance and TLS memory headroom need testing. The initial build
rendered successfully in TigerVNC, but physical VGA bounced during an active
viewer session and stabilized when it disconnected. Re-test physical VGA
and viewer together, including idle prompt, scrolling and graphical apps,
before adding remote input. The precise cause of the instability is not yet
confirmed.

Host tests cover pixel formats, bounds, handshake, partial reads/writes,
raw rectangle bytes, unchanged updates, changed pixels, partial refresh,
format invalidation, write pacing and timeout using a simulated display/transport.
Do not promote to production until hardware and viewer qualification.
