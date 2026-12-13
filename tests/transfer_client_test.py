# SPDX-License-Identifier: GPL-3.0-only
import importlib.util
import pathlib
import tempfile
import unittest
from unittest.mock import patch

spec = importlib.util.spec_from_file_location("remote", pathlib.Path(__file__).resolve().parents[1] / "tools/vega_remote.py")
remote = importlib.util.module_from_spec(spec)
spec.loader.exec_module(remote)


class TransferTests(unittest.TestCase):
    def test_names(self):
        for name in ("../X", "A/B", "VGT123.TMP", "123456789.TXT", "A B"):
            with self.assertRaises(ValueError):
                remote.transfer_name(name)
        self.assertEqual(remote.transfer_name("DATA.BIN"), "DATA.BIN")

    def test_upload(self):
        with tempfile.TemporaryDirectory() as directory:
            src = pathlib.Path(directory) / "source"
            data = bytes(range(130))
            src.write_bytes(data)
            with patch.object(remote, "request", side_effect=[b"OK"]*4+[b"END"]) as req:
                self.assertEqual(remote.upload(None, src, "DATA.BIN"), 130)
                self.assertEqual(req.call_args_list[0].args[1], "PUT DATA.BIN 130")
                self.assertEqual(req.call_args_list[3].args[1], "DATA " + data[128:].hex())

    def test_download_and_no_overwrite(self):
        with tempfile.TemporaryDirectory() as directory:
            dest = pathlib.Path(directory) / "output"
            with patch.object(remote, "request", side_effect=[b"SIZE 3", b"DATA 00ff01", b"END"]):
                self.assertEqual(remote.download(None, "DATA.BIN", dest), 3)
            self.assertEqual(dest.read_bytes(), b"\x00\xff\x01")
            with self.assertRaises(FileExistsError):
                remote.download(None, "DATA.BIN", dest)

    def test_incomplete_download(self):
        with tempfile.TemporaryDirectory() as directory:
            dest = pathlib.Path(directory) / "output"
            with patch.object(remote, "request", side_effect=[b"SIZE 3", b"END", b"OK"]):
                with self.assertRaises(ValueError):
                    remote.download(None, "DATA.BIN", dest)
            self.assertEqual(list(pathlib.Path(directory).iterdir()), [])


if __name__ == "__main__":
    unittest.main()
