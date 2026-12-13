# Vega networking lab

The Wi-Fi radio starts automatically after a network has been saved and enabled. First use remains opt-in. No access point or listener is created.

- `WIFI SCAN` starts the radio and lists up to 16 nearby 2.4 GHz networks.
- `WIFI CONNECT` asks for a case-sensitive SSID and WPA2-or-better key.
- `WIFI LEGACY` explicitly opts into a lower authentication threshold for isolated WEP networks. WEP is insecure; do not use it on a trusted LAN.
- `WIFI STATUS` or `IP` shows association, signal, IP and gateway.
- `WIFI OFF` stops and deinitializes the driver. The default event loop/netif core may remain allocated.
- Escape cancels credential entry. Keys are not echoed. Credentials are saved in internal NVS (not encrypted by this firmware). Use WIFI FORGET to remove the logical saved record.
- `MEM` compares internal and DMA heap before and after radio activation.

The revised low-buffer profile uses 6 static RX, 8 static TX and at most 16 dynamic RX buffers, with eligible Wi-Fi/lwIP allocations preferring PSRAM. The provisional preflight checks 48,000 bytes of internal 8-bit heap, 32,000 DMA bytes and a 4,096-byte contiguous DMA block; the driver must still initialize successfully and retain an 8 KiB internal margin. These limits are experimental, not proof of compatibility. Check scan with VGA and SD active, association/DHCP on a trusted WPA2 test network, then isolated legacy Wi-Fi, then radio off and TesseraGrid. Record heap and failures. Persistence and reconnect behavior require hardware testing. Bluetooth, ping, DNS, NTP and HB Link are future milestones.

- WIFI ON resumes a saved connection; WIFI OFF persists the disabled state.
- WIFI FORGET removes the saved record. Connection attempts are asynchronous; the shell periodically retries disconnected stations.

## Local network utilities

ifconfig and netstat display the current station configuration; netstat does not enumerate sockets. nslookup HOST resolves IPv4 through the configured DNS server (lwIP retry policy applies). tcpcheck IPv4 PORT attempts one TCP connection, with a three-second nonblocking connect timeout. No payload is sent. uptime reports time since boot. These tools are local-console-only and refuse network probes when internal heap is below 12 KiB. Physical testing pending.

## HB Link Life worker (development)

`HBLIFE HEX` accepts 3-10 packed rows (two hex digits each, LSB first),
including the top and bottom halo rows. It returns `HBLIFE HEX` for the
1-8 interior rows using fixed-edge Conway B3/S23. Example: `HBLIFE 001c0000`
returns `HBLIFE 0808`. Available locally and over the authenticated remote
console; use TLS for network tests. No storage writes, credential changes,
or remote administrative privileges are required. Host regression tests
compare 512 deterministic inputs with the existing TesseraGrid engine.
Physical firmware qualification is pending.
