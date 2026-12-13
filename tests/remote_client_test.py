# SPDX-License-Identifier: GPL-3.0-only
import hashlib
import hmac
import importlib.util
import io
import pathlib
import socket
import ssl
import threading
import unittest
from unittest.mock import Mock, patch

spec = importlib.util.spec_from_file_location("vega_remote", pathlib.Path(__file__).resolve().parents[1] / "tools/vega_remote.py")
remote = importlib.util.module_from_spec(spec)
spec.loader.exec_module(remote)


class RemoteClientTests(unittest.TestCase):
    def test_paint_frame_all_sixteen_inks(self):
        pixels = bytes(range(16)) * 48
        stream = io.StringIO()
        with patch.object(remote.sys, "stdout", stream), patch.object(stream, "isatty", return_value=True):
            remote.Console.frame(b"FRAME PAINT 0 0 0 0 " + pixels.hex().encode())
            display = stream.getvalue()
            self.assertIn("Vega Paint", display)
            self.assertIn("\x1b[106m", display)
            self.assertIn("\x1b[100m", display)
            stream.seek(0)
            stream.truncate(0)
            remote.Console.frame(b"FRAME PAINT 0 0 0 0 " + (bytes([16]) * 768).hex().encode())
            self.assertEqual(stream.getvalue(), "")

    def test_packet_and_sequence(self):
        key = bytes(range(32))
        nonce = "0123456789abcdef0123456789abcdef"
        expected = hmac.new(key, b"0123456789abcdef0123456789abcdef:0:RUN ls", hashlib.sha256).hexdigest()
        self.assertEqual(remote.packet(key, nonce, 0, "RUN ls"), expected.encode() + b" RUN ls\n")
        self.assertNotEqual(remote.packet(key, nonce, 1, "RUN ls"), remote.packet(key, nonce, 0, "RUN ls"))
        self.assertNotEqual(remote.packet(key, nonce, 0, "RUN cat"), remote.packet(key, nonce, 0, "RUN ls"))

    def test_socket_framing(self):
        a, b = socket.socketpair()
        nonce = "0123456789abcdef0123456789abcdef"
        key = bytes(range(32))
        with a, b:
            b.sendall(b"VEGA1 " + nonce.encode() + b"\n")
            c = remote.Console(a, key)
            c.send("PING")
            self.assertEqual(b.recv(512), remote.packet(key, nonce, 0, "PING"))
            c.send("STATE")
            self.assertEqual(b.recv(512), remote.packet(key, nonce, 1, "STATE"))
            b.sendall(b"O 68656c6c6f\nDONE\n")
            c.receive()
            self.assertEqual(c.pop(), b"O 68656c6c6f")
            self.assertEqual(c.pop(), b"DONE")
            self.assertIsNone(c.pop())

    def test_finish_session_sends_quit_and_waits(self):
        console = Mock()
        remote.finish_session(console)
        console.send.assert_called_once_with("QUIT")
        console.sock.wait_closed.assert_called_once_with()

    def test_finish_session_ignores_disconnect(self):
        console = Mock()
        console.send.side_effect = BrokenPipeError()
        remote.finish_session(console)
        console.sock.wait_closed.assert_not_called()

    def test_wait_closed_is_bounded(self):
        a, b = socket.socketpair()
        with a, b:
            transport = object.__new__(remote.TLSTransport)
            transport.raw = a
            self.assertFalse(transport.wait_closed(timeout=0.01))
            b.close()
            self.assertTrue(transport.wait_closed(timeout=0.1))

    @unittest.skipUnless(getattr(ssl, "HAS_PSK", False), "PSK unavailable")
    def test_tls_transport(self):
        a, b = socket.socketpair()
        key = bytes(range(32))  # public synthetic fixture
        nonce = b"0123456789abcdef0123456789abcdef"
        failures = []
        def server():
            try:
                ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
                ctx.minimum_version = ctx.maximum_version = ssl.TLSVersion.TLSv1_2
                ctx.set_ciphers("PSK-AES128-GCM-SHA256")
                ctx.set_psk_server_callback(lambda identity: key if identity == "vega" else b"")
                with ctx.wrap_socket(b, server_side=True) as peer:
                    peer.sendall(b"VEGA1 " + nonce + b"\n")
                    self.assertEqual(peer.recv(512), remote.packet(key, nonce.decode(), 0, "PING"))
                    peer.sendall(b"PONG\n")
            except Exception as error:
                failures.append(error)
        b.settimeout(5)
        thread = threading.Thread(target=server, daemon=True)
        thread.start()
        with a:
            transport = remote.TLSTransport(a, key)
            c = remote.Console(transport, key)
            c.send("PING")
            c.receive()
            self.assertEqual(c.pop(), b"PONG")
        thread.join(6)
        self.assertFalse(thread.is_alive())
        self.assertEqual(failures, [])


if __name__ == "__main__":
    unittest.main()
