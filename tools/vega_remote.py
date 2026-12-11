#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Vega/OS authenticated LAN console. Python 3 standard library only."""
import argparse
import getpass
import hashlib
import hmac
import ipaddress
import os
import pathlib
import re
import tempfile
import time
import select
import socket
import ssl
import subprocess
import sys
import termios
import tty


def packet(key, nonce, seq, payload):
    message = f"{nonce}:{seq}:{payload}".encode("ascii")
    return hmac.new(key, message, hashlib.sha256).hexdigest().encode() + b" " + payload.encode("ascii") + b"\n"


class NetcatTransport:
    """Use macOS netcat for the TCP stream; authentication stays in Console."""
    def __init__(self, host):
        address = str(ipaddress.IPv4Address(host))
        self.process = subprocess.Popen(
            ["/usr/bin/nc", "-G", "5", address, "4627"],
            stdin=subprocess.PIPE, stdout=subprocess.PIPE, bufsize=0,
        )

    def fileno(self):
        return self.process.stdout.fileno()

    def recv(self, size):
        return os.read(self.fileno(), size)

    def sendall(self, data):
        while data:
            count = os.write(self.process.stdin.fileno(), data)
            if count <= 0:
                raise OSError("netcat write failed")
            data = data[count:]

    def __enter__(self):
        return self

    def __exit__(self, *args):
        self.process.stdin.close()
        if self.process.poll() is None:
            self.process.terminate()
        try:
            self.process.wait(timeout=2)
        except subprocess.TimeoutExpired:
            self.process.kill()
            self.process.wait()
        self.process.stdout.close()


class TLSTransport:
    """TLS 1.2 PSK over a socket or the macOS netcat byte stream."""
    def __init__(self, raw, key):
        if not getattr(ssl, "HAS_PSK", False):
            raise ValueError("TLS PSK requires Python 3.13+ with PSK support")
        self.raw = raw
        self.incoming, self.outgoing = ssl.MemoryBIO(), ssl.MemoryBIO()
        ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_CLIENT)
        ctx.check_hostname = False
        # PSK authenticates both peers; no certificate is used.
        ctx.verify_mode = ssl.CERT_NONE
        ctx.minimum_version = ctx.maximum_version = ssl.TLSVersion.TLSv1_2
        ctx.set_ciphers("PSK-AES128-GCM-SHA256")
        ctx.set_psk_client_callback(lambda hint: ("vega", key))
        self.tls = ctx.wrap_bio(self.incoming, self.outgoing, server_side=False)
        self._operate(self.tls.do_handshake)
        if self.tls.cipher()[0] != "PSK-AES128-GCM-SHA256":
            raise ValueError("Unexpected TLS cipher")

    def fileno(self):
        return self.raw.fileno()

    def pending(self):
        return self.tls.pending() or self.incoming.pending

    def _flush(self):
        while self.outgoing.pending:
            self.raw.sendall(self.outgoing.read())

    def _operate(self, operation):
        deadline = time.monotonic() + 10
        while True:
            try:
                result = operation()
                self._flush()
                return result
            except ssl.SSLWantWriteError:
                self._flush()
            except ssl.SSLWantReadError:
                self._flush()
                remaining = deadline - time.monotonic()
                if remaining <= 0 or not select.select([self.raw], [], [], remaining)[0]:
                    raise TimeoutError("TLS receive timed out")
                data = self.raw.recv(16384)
                if not data:
                    raise EOFError("TLS peer disconnected")
                self.incoming.write(data)

    def recv(self, size):
        return self._operate(lambda: self.tls.read(size))

    def sendall(self, data):
        while data:
            n = self._operate(lambda: self.tls.write(data))
            data = data[n:]

    def wait_closed(self, timeout=2):
        """Wait briefly for the server to close TCP after authenticated QUIT."""
        deadline = time.monotonic() + timeout
        while True:
            remaining = deadline - time.monotonic()
            if remaining <= 0 or not select.select([self.raw], [], [], remaining)[0]:
                return False
            if not self.raw.recv(4096):
                return True


def finish_session(console):
    # Old firmware closes on QUIT without a response. Do not replay commands
    # or report an already completed operation as failed if teardown fails.
    try:
        console.send("QUIT")
        console.sock.wait_closed()
    except (OSError, EOFError):
        pass


def readable(transport, timeout):
    return bool(getattr(transport, "pending", lambda: 0)() or
                select.select([transport], [], [], timeout)[0])


class Console:
    def __init__(self, sock, key):
        self.sock, self.key = sock, key
        self.buffer = bytearray()
        self.seq = 0
        while b"\n" not in self.buffer:
            if not readable(self.sock, 10):
                raise TimeoutError("Vega greeting timed out")
            self.receive()
        greeting = self.pop()
        if not greeting.startswith(b"VEGA1 ") or len(greeting) != 38:
            raise ValueError("unexpected Vega greeting")
        self.nonce = greeting[6:].decode("ascii")
        bytes.fromhex(self.nonce)

    def receive(self):
        data = self.sock.recv(4096)
        if not data:
            raise EOFError("Vega disconnected")
        self.buffer.extend(data)
        if len(self.buffer) > 16384:
            raise ValueError("oversized response")

    def pop(self):
        if b"\n" not in self.buffer:
            return None
        line, _, rest = self.buffer.partition(b"\n")
        self.buffer = bytearray(rest)
        return bytes(line)

    def send(self, payload):
        self.sock.sendall(packet(self.key, self.nonce, self.seq, payload))
        self.seq += 1

    @staticmethod
    def frame(line):
        if not sys.stdout.isatty():
            return
        _, kind, sx, sy, gen, pop, payload = line.split(b" ", 6)
        x, y = int(sx), int(sy)
        data = bytes.fromhex(payload.decode("ascii"))
        rows = []
        if kind == b"LIFE" and len(data) == 512:
            # Two cell rows per terminal row, compact live state preview.
            for j in range(0, 64, 2):
                row = []
                for i in range(64):
                    a, b = j * 64 + i, (j + 1) * 64 + i
                    if x == i and y in (j, j + 1):
                        row.append("@")
                    else:
                        row.append(" ▀▄█"[((data[a//8] >> (a%8)) & 1) + 2*((data[b//8] >> (b%8)) & 1)])
                rows.append("".join(row))
            heading = f"TesseraGrid  GEN {int(gen)}  POP {int(pop)}  | Q exits"
        elif kind == b"PAINT" and len(data) == 768:
            palette = [40, 44, 42, 46, 41, 45, 103, 107, 43, 47, 100, 101, 102, 104, 105, 106]
            if any(v > 15 for v in data):
                return
            for j in range(24):
                rows.append("".join(f"\x1b[{palette[data[j*32+i]]}m" + ("[]" if (i,j)==(x,y) else "  ") for i in range(32)) + "\x1b[0m")
            heading = "Vega Paint | WASD, Space, 0-9, [ ], C, Q"
        else:
            return
        sys.stdout.write("\x1b[H\x1b[2J" + heading + "\r\n" + "\r\n".join(rows) + "\r\n")
        sys.stdout.flush()

    def run(self, command):
        if not command or len(command) > 191 or any(not 32 <= ord(c) <= 126 for c in command):
            raise ValueError("command must be 1-191 printable ASCII characters")
        self.send("RUN " + command)
        fd = sys.stdin.fileno()
        interactive = sys.stdin.isatty()
        previous = termios.tcgetattr(fd) if interactive else None
        accepted = False
        try:
            if interactive:
                tty.setraw(fd)
            while True:
                while (line := self.pop()) is not None:
                    if line == b"OK":
                        accepted = True
                    elif line == b"DONE":
                        return True
                    elif line.startswith(b"O "):
                        sys.stdout.buffer.write(bytes.fromhex(line[2:].decode("ascii")))
                        sys.stdout.buffer.flush()
                    elif line.startswith(b"F "):
                        self.frame(line)
                    elif line.startswith(b"ERR "):
                        print(line.decode("ascii", "replace"), file=sys.stderr)
                        if not accepted:
                            return False
                readers = [self.sock] + ([fd] if interactive and accepted else [])
                ready = [self.sock] if getattr(self.sock, "pending", lambda: 0)() else select.select(readers, [], [], None)[0]
                if self.sock in ready:
                    self.receive()
                if fd in ready:
                    k = os.read(fd, 1)
                    if not k or k == b"\x1d":  # Ctrl-] disconnects locally
                        return False
                    if 0 < k[0] < 128:
                        self.send(f"KEY {k[0]:02x}")
        finally:
            if previous is not None:
                termios.tcsetattr(fd, termios.TCSADRAIN, previous)


TRANSFER_MAX = 65536
CHUNK = 64


def transfer_name(name):
    if not re.fullmatch(r"[A-Za-z0-9_-]{1,8}(\.[A-Za-z0-9_-]{1,3})?", name) or name.upper().startswith("VGT"):
        raise ValueError("Use a FAT 8.3 filename outside the VGT staging namespace")
    return name


def request(console, command):
    console.send(command)
    while (reply := console.pop()) is None:
        if not readable(console.sock, 10):
            raise TimeoutError("Transfer response timed out")
        console.receive()
    if reply.startswith(b"ERR "):
        raise ValueError(reply.decode("ascii", "replace"))
    return reply


def expect(console, command, reply):
    if request(console, command) != reply:
        raise ValueError("Unexpected transfer response")


def upload(console, local, remote):
    name = transfer_name(remote)
    with open(local, "rb") as src:
        data = src.read(TRANSFER_MAX + 1)
    if len(data) > TRANSFER_MAX:
        raise ValueError("File exceeds 64 KiB")
    expect(console, f"PUT {name} {len(data)}", b"OK")
    try:
        for offset in range(0, len(data), CHUNK):
            expect(console, "DATA " + data[offset:offset+CHUNK].hex(), b"OK")
        expect(console, "COMMIT", b"END")
    except BaseException:
        # Closing the connection also discards an incomplete upload.
        try:
            expect(console, "ABORT", b"OK")
        except Exception:
            pass
        raise
    return len(data)


def download(console, remote, local):
    name = transfer_name(remote)
    dest = pathlib.Path(local)
    if dest.exists() or dest.is_symlink():
        raise FileExistsError("Local destination already exists")
    reply = request(console, "GET " + name)
    if not re.fullmatch(rb"SIZE [0-9]{1,5}", reply):
        raise ValueError("Unexpected download size")
    size = int(reply[5:])
    if size > TRANSFER_MAX:
        raise ValueError("File exceeds 64 KiB")
    temporary = None
    try:
        with tempfile.NamedTemporaryFile(dir=dest.parent, prefix=".vega-", delete=False) as out:
            temporary = pathlib.Path(out.name)
            received = 0
            while received < size:
                reply = request(console, "NEXT")
                if not re.fullmatch(rb"DATA (?:[0-9a-f]{2}){1,64}", reply):
                    raise ValueError("Invalid download chunk")
                data = bytes.fromhex(reply[5:].decode("ascii"))
                if received + len(data) > size:
                    raise ValueError("Download exceeds declared size")
                out.write(data)
                received += len(data)
            expect(console, "NEXT", b"END")
        # Publish only a complete file; hard link refuses an existing destination.
        os.link(temporary, dest)
    except BaseException:
        try:
            expect(console, "ABORT", b"OK")
        except Exception:
            pass
        raise
    finally:
        if temporary is not None:
            temporary.unlink(missing_ok=True)
    return size


def vnc_bridge(console, port):
    # One local viewer only. RFB security type None is confined to this
    # loopback stream; the actual network transport is authenticated TLS.
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as listener:
        listener.bind(("127.0.0.1", port))
        listener.listen(1)
        listener.settimeout(60)
        print(f"Start TigerVNC at 127.0.0.1::{port} (view only).", flush=True)
        viewer, _ = listener.accept()
        with viewer:
            viewer.settimeout(10)
            if request(console, "VNC") != b"RFB":
                raise ValueError("Vega does not support the VNC lab profile")
            if console.buffer:
                viewer.sendall(console.buffer)
                console.buffer.clear()
            while True:
                ready, _, _ = select.select([viewer, console.sock], [], [], .1)
                if viewer in ready:
                    data = viewer.recv(4096)
                    if not data:
                        return
                    console.sock.sendall(data)
                if console.sock in ready or console.sock.pending():
                    data = console.sock.recv(4096)
                    if not data:
                        return
                    viewer.sendall(data)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("host", help="Vega IPv4 address")
    parser.add_argument("command", nargs="*", help="one command; omit for interactive console")
    parser.add_argument("--transport", choices=("socket", "nc"), default="socket", help="nc uses macOS netcat for the TCP connection")
    parser.add_argument("--keychain", action="store_true", help="read the session key from macOS Keychain")
    parser.add_argument("--tls", action="store_true", help="require TLS PSK; never fall back to plaintext")
    transfers = parser.add_mutually_exclusive_group()
    transfers.add_argument("--put", nargs=2, metavar=("LOCAL", "REMOTE"), help="upload a file to Vega DATA")
    transfers.add_argument("--get", nargs=2, metavar=("REMOTE", "LOCAL"), help="download a file from Vega DATA")
    transfers.add_argument("--vnc", type=int, metavar="LOCAL_PORT", help="one-shot loopback RFB bridge (diagnostic only)")
    args = parser.parse_args()
    if args.vnc is not None and (not args.tls or args.command or not 1024 <= args.vnc <= 65535):
        parser.error("VNC requires TLS, no command and a local port 1024-65535")
    if (args.put or args.get) and (not args.tls or args.command):
        parser.error("file transfers require TLS and no shell command")
    try:
        if args.keychain:
            result = subprocess.run(
                ["/usr/bin/security", "find-generic-password", "-a", getpass.getuser(),
                 "-s", ("Vega/OS TLS " if args.tls else "Vega/OS ") + args.host, "-w"],
                stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, check=False,
            )
            if result.returncode:
                raise ValueError("No saved Vega key; run vega pair-usb for TLS")
            secret = bytes.fromhex(result.stdout.decode("ascii").strip())
        else:
            secret = bytes.fromhex(getpass.getpass("Vega session key: "))
        if len(secret) != 32:
            raise ValueError("expected a 64-digit hexadecimal session key")
        transport = NetcatTransport(args.host) if args.transport == "nc" else socket.create_connection((args.host, 4627), timeout=10)
        with transport as raw:
            if isinstance(raw, socket.socket):
                raw.settimeout(None)
            sock = TLSTransport(raw, secret) if args.tls else raw
            console = Console(sock, secret)
            console.send("PING")
            while b"\n" not in console.buffer:
                if not readable(sock, 10):
                    raise TimeoutError("Vega authentication timed out")
                console.receive()
            if console.pop() != b"PONG":
                raise ValueError("Vega authentication failed")
            print("Vega authenticated.")
            if args.vnc is not None:
                vnc_bridge(console, args.vnc)
                return 0
            if args.put or args.get:
                count = upload(console, *args.put) if args.put else download(console, *args.get)
                print(f"Transferred {count} bytes.")
                finish_session(console)
                return 0
            if args.command:
                result = console.run(" ".join(args.command))
                if args.tls:
                    finish_session(console)
                return 0 if result else 1
            print("Vega remote console. Type exit to disconnect; Ctrl-] exits a running session.")
            while True:
                cmd = input("vega> ").strip()
                if cmd.lower() == "exit":
                    if args.tls:
                        finish_session(console)
                    return 0
                if cmd and not console.run(cmd):
                    if args.tls:
                        finish_session(console)
                    return 1
    except (OSError, ValueError, EOFError, KeyboardInterrupt) as exc:
        print(f"Remote console: {exc or 'disconnected'}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
