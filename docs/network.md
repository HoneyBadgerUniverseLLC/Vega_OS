# Vega networking lab

The Wi-Fi radio is disabled at boot. First-generation station mode is opt-in. No access point or listener is created.

- `WIFI SCAN` starts the radio and lists up to 16 nearby 2.4 GHz networks.
- `WIFI CONNECT` asks for a case-sensitive SSID and WPA2-or-better key.
- `WIFI LEGACY` explicitly opts into a lower authentication threshold for isolated WEP networks. WEP is insecure; do not use it on a trusted LAN.
- `WIFI STATUS` or `IP` shows association, signal, IP and gateway.
- `WIFI OFF` stops and deinitializes the driver. The default event loop/netif core may remain allocated.
- Escape cancels credential entry. Keys are not echoed or persisted; re-enter after reboot.
- `MEM` compares internal and DMA heap before and after radio activation.

The revised low-buffer profile uses 6 static RX, 8 static TX and at most 16 dynamic RX buffers, with eligible Wi-Fi/lwIP allocations preferring PSRAM. The provisional preflight checks 48,000 bytes of internal 8-bit heap, 32,000 DMA bytes and a 4,096-byte contiguous DMA block; the driver must still initialize successfully and retain an 8 KiB internal margin. These limits are experimental, not proof of compatibility. Check scan with VGA and SD active, association/DHCP on a trusted WPA2 test network, then isolated legacy Wi-Fi, then radio off and TesseraGrid. Record heap and failures. The network layer is not yet hardware-tested. Bluetooth, ping, DNS, NTP and HB Link are future milestones.
