"""PINE client for PCSX2 (TCP 127.0.0.1:slot on Windows; PCSX2 v2.8.2 pcsx2/PINE.cpp).

Message: u32 total size (header included), then one or more commands, each an
opcode byte followed by its little-endian arguments. Reply: u32 total size, u8
result (0 = OK, 0xFF = failed), then the values of every command in order.
Memory reads fail (0xFF) while no game runs (VMManager::HasValidVM).
"""

import socket
import struct
import threading

READ8, READ16, READ32, READ64 = 0, 1, 2, 3
WRITE8, WRITE16, WRITE32, WRITE64 = 4, 5, 6, 7
VERSION, SAVE_STATE, LOAD_STATE = 8, 9, 0x0A
TITLE, ID, UUID, GAME_VERSION, STATUS = 0x0B, 0x0C, 0x0D, 0x0E, 0x0F

STATUS_NAMES = {0: "running", 1: "paused", 2: "shutdown"}


class PineError(RuntimeError):
    pass


class Pine:
    def __init__(self, slot=28011, timeout=3.0):
        self.sock = socket.create_connection(("127.0.0.1", slot), timeout=timeout)
        self.sock.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
        self._lock = threading.Lock()

    def close(self):
        try:
            self.sock.close()
        except OSError:
            pass

    def _recv_exact(self, n):
        buf = b""
        while len(buf) < n:
            chunk = self.sock.recv(n - len(buf))
            if not chunk:
                raise PineError("connection closed")
            buf += chunk
        return buf

    def _call(self, payload):
        with self._lock:
            self.sock.sendall(struct.pack("<I", len(payload) + 4) + payload)
            size = struct.unpack("<I", self._recv_exact(4))[0]
            body = self._recv_exact(size - 4)
        if body[0] != 0:
            raise PineError("command failed (no game running?)")
        return body[1:]

    def _string(self, op):
        data = self._call(bytes([op]))
        n = struct.unpack_from("<I", data)[0]
        return data[4:4 + n].split(b"\0", 1)[0].decode("utf-8", errors="replace")

    def version(self):
        return self._string(VERSION)

    def title(self):
        return self._string(TITLE)

    def game_id(self):
        return self._string(ID)

    def game_uuid(self):
        return self._string(UUID)

    def game_version(self):
        return self._string(GAME_VERSION)

    def status(self):
        return STATUS_NAMES.get(struct.unpack("<I", self._call(bytes([STATUS])))[0], "unknown")

    def read32(self, addr):
        return struct.unpack("<I", self._call(struct.pack("<BI", READ32, addr)))[0]

    def read_words(self, addrs):
        """Several 32-bit reads in one message."""
        payload = b"".join(struct.pack("<BI", READ32, a) for a in addrs)
        return list(struct.unpack("<%dI" % len(addrs), self._call(payload)))

    def write32(self, addr, value):
        self._call(struct.pack("<BII", WRITE32, addr, value))

    def save_state(self, slot):
        self._call(bytes([SAVE_STATE, slot]))

    def load_state(self, slot):
        self._call(bytes([LOAD_STATE, slot]))
