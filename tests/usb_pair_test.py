# SPDX-License-Identifier: GPL-3.0-only
import importlib.util
import pathlib
import unittest

spec = importlib.util.spec_from_file_location("pair_usb", pathlib.Path(__file__).resolve().parents[1] / "tools/vega_pair_usb.py")
pair = importlib.util.module_from_spec(spec)
spec.loader.exec_module(pair)


class FakePort:
    def __init__(self, chunks):
        self.chunks = iter(chunks)
        self.writes = []

    def read(self, size):
        return next(self.chunks, b"")

    def write(self, data):
        self.writes.append(data)
        return len(data)

    def flush(self):
        pass


class PairingTest(unittest.TestCase):
    fixture = bytes(range(32))

    def test_physical_arm_required_and_send_once(self):
        port = FakePort([b"boot log\nVEGA-USB-REA", b"DY-1\n",
                         b"VEGA-USB-READY-1\nVEGA-USB-SAVED-1\n"])
        pair.provision(port, self.fixture)
        self.assertEqual(port.writes, [b"VP1 " + self.fixture.hex().encode() + b"\n"])

    def test_unarmed_never_sends(self):
        port = FakePort([b"VEGA-USB-SAVED-1\n"])
        with self.assertRaises(TimeoutError):
            pair.provision(port, self.fixture, timeout=0.01)
        self.assertEqual(port.writes, [])

    def test_failed_save(self):
        port = FakePort([b"VEGA-USB-READY-1\nVEGA-USB-FAILED-1\n"])
        with self.assertRaises(ValueError):
            pair.provision(port, self.fixture)


if __name__ == "__main__":
    unittest.main()
