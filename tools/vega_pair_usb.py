#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Create a new local pairing using an explicitly armed Vega USB receiver."""
import argparse
import ipaddress
import pathlib
import secrets
import subprocess
import sys
import time

READY = b"VEGA-USB-READY-1"
SAVED = b"VEGA-USB-SAVED-1"
FAILED = b"VEGA-USB-FAILED-1"


def provision(port, pairing, timeout=90):
    if len(pairing) != 32:
        raise ValueError("Invalid pairing length")
    end = time.monotonic() + timeout
    pending = bytearray()
    sent = False
    while time.monotonic() < end:
        data = port.read(256)
        if not data:
            continue
        pending.extend(data)
        while b"\n" in pending:
            line, _, rest = pending.partition(b"\n")
            pending = bytearray(rest)
            line = line.strip()
            if line == READY and not sent:
                packet = b"VP1 " + pairing.hex().encode("ascii") + b"\n"
                if port.write(packet) != len(packet):
                    raise OSError("Incomplete USB write")
                port.flush()
                sent = True
            elif line == SAVED and sent:
                return
            elif line == FAILED and sent:
                raise ValueError("Vega did not save pairing")
        if len(pending) > 4096:
            pending.clear()
    raise TimeoutError("USB pairing timed out; no confirmed save")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", required=True)
    parser.add_argument("--host", required=True)
    args = parser.parse_args()
    try:
        import serial
        host = str(ipaddress.IPv4Address(args.host))
        store = pathlib.Path(__file__).resolve().parents[1] / ".host-build/vega-keychain-store"
        if not store.is_file():
            raise ValueError("Keychain helper not built")
        pairing = secrets.token_bytes(32)
        port = serial.Serial(port=None, baudrate=115200, timeout=0.2,
                             write_timeout=3, exclusive=True)
        port.dtr = False
        port.rts = False
        port.port = args.port
        port.open()
        try:
            print("Type REMOTE USB on Vega. No key entry required.", flush=True)
            provision(port, pairing)
        finally:
            port.close()
        result = subprocess.run([str(store), host],
                                input=pairing.hex().encode("ascii"), check=False)
        if result.returncode:
            raise ValueError("Keychain save failed")
        print("USB pairing saved on Vega and in macOS Keychain.")
        return 0
    except (OSError, ValueError, ImportError, TimeoutError, KeyboardInterrupt):
        print("USB pairing did not complete. Retry the local pairing command.", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
