# Mouse and Bluetooth

Connect the PS/2 mouse and keyboard while Vega is powered off. The firmware
initializes both ports using FabGL's VGA32 preset. MOUSE reports detection.
Burrows supports pointer movement, tile selection and left-click launch;
Paint supports pointer movement, left-button sketching and palette clicks.
Keyboard controls remain available. Test absent mouse, all buttons, edges,
launch/exit loops, VGA rendering, Wi-Fi and free internal/DMA heap.

Bluetooth is a separate optional BLE lab configuration initially:

    idf.py -B build-ble -DSDKCONFIG=sdkconfig.ble -DSDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.ble.defaults" reconfigure
    python3 tools/patch_fabgl.py
    idf.py -B build-ble build

BT ON explicitly initializes NimBLE only if the provisional internal heap
budget is met; BT SCAN runs a bounded passive five-second scan, BT STATUS
reports state and count of advertisement reports, BT STOP cancels scanning.
The stack remains allocated until reboot. No discoverability, automatic
connections, pairing, wireless HID, audio or file exchange yet. Bluetooth
Classic hardware capability is not Classic software support. No remote BT
commands. The guard may refuse on the current VGA profile; qualify a lower
memory video profile and tune using measurements, never by removing it.
Next: authenticated BLE HID host and secure pairing/revocation, then evaluate
Classic HID and audio separately. Preserve known-good firmware and NVS.
All firmware-specific work requires build and board qualification.

## Connectivity direction

A wireless keyboard/mouse frees the dedicated PS/2 ports for experiments,
not arbitrary 3.3 V GPIO. Verify board schematic, pull-ups, voltage levels,
pin multiplexing and FabGL peripheral ownership before reassigning either
port. Never drive a live PS/2 line push-pull or connect powered rails.

- BLE HID host: secure local pairing, bonded-device allowlist, explicit
  disconnect/forget, validated mouse/keyboard reports and input arbitration.
- Mac connection: authenticated BLE GATT HB Link service; discoverable only
  on explicit local request, encrypted/bonded sessions and bounded messages.
  macOS client should use CoreBluetooth; retain Wi-Fi and serial transports.
- Investigate Classic HID/SPP and A2DP independently after measuring flash,
  internal/DMA heap and Wi-Fi coexistence. NimBLE alone does not support them.
- PS/2 repurposing: software-selectable port ownership only after hardware
  validation; provide a safe boot/recovery path with a wired keyboard.

Do not start a wireless keyboard emulator that sends input to the Mac
without deliberate pairing and user-controlled activation. Keep protocol
and physical tests separate. No Bluetooth connection or I/O reassignment
has been qualified yet.

## Dual-mode Bluetooth qualification candidate

The optional `sdkconfig.dual-bt.defaults` uses Bluedroid for both Classic
Bluetooth (BR/EDR) and BLE. It is separate from the standard, diagnostic,
and NimBLE-only profiles. `BT ON` initializes both radio modes, `BT CLASSIC`
starts Classic inquiry, `BT BLE` / `BT SCAN` starts bounded passive BLE
scanning, and `BT STOP` requests cancellation. `BT STATUS` reports counts.
No device connection, HID, SPP, audio, bonding, or discoverable service is
claimed. The radio starts off; no network commands can enable it.
The provisional memory guard may refuse the current VGA configuration;
measure heap and display/network stability before adjusting it. Build and
physical tests are outstanding. Do not flash in place of accepted firmware.
