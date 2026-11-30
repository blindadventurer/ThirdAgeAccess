"""Fast reads of PS2 main RAM straight from the PCSX2 process.

PCSX2 v2.8.2 exports `EEmem` (pcsx2/Memory.cpp:81, `_declspec(dllexport) uptr EEmem`):
a pointer-sized variable holding the host address of the 32 MB EE main memory.
We find the export in pcsx2-qt.exe on disk, add the module's load address in the
running process, read the pointer, then ReadProcessMemory any PS2 address
(physical address = PS2 address & 0x1FFFFFFF for main RAM).
"""

import ctypes
import struct
from ctypes import wintypes

EE_SIZE = 32 * 1024 * 1024

_k32 = ctypes.WinDLL("kernel32", use_last_error=True)
_psapi = ctypes.WinDLL("psapi", use_last_error=True)
_k32.OpenProcess.restype = wintypes.HANDLE
_k32.ReadProcessMemory.argtypes = [wintypes.HANDLE, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_size_t,
                                   ctypes.POINTER(ctypes.c_size_t)]
_psapi.EnumProcessModulesEx.argtypes = [wintypes.HANDLE, ctypes.POINTER(wintypes.HMODULE), wintypes.DWORD,
                                        ctypes.POINTER(wintypes.DWORD), wintypes.DWORD]
_psapi.GetModuleFileNameExW.argtypes = [wintypes.HANDLE, wintypes.HMODULE, wintypes.LPWSTR, wintypes.DWORD]


def export_rva(exe_path, name):
    """RVA of an exported symbol, read from the PE file's export directory."""
    data = open(exe_path, "rb").read()
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    opt = pe + 24
    magic = struct.unpack_from("<H", data, opt)[0]
    dirs = opt + (112 if magic == 0x20B else 96)
    exp_rva, _ = struct.unpack_from("<II", data, dirs)
    nsec = struct.unpack_from("<H", data, pe + 6)[0]
    sec0 = opt + struct.unpack_from("<H", data, pe + 20)[0]
    sections = [struct.unpack_from("<8sIIII", data, sec0 + i * 40) for i in range(nsec)]

    def off(rva):
        for _, vsize, vaddr, rsize, raw in sections:
            if vaddr <= rva < vaddr + max(vsize, rsize):
                return rva - vaddr + raw
        raise ValueError("rva %x outside sections" % rva)

    e = off(exp_rva)
    n_names, funcs, names, ords = struct.unpack_from("<IIII", data, e + 24)
    for i in range(n_names):
        name_off = off(struct.unpack_from("<I", data, off(names) + 4 * i)[0])
        if data[name_off:data.index(b"\0", name_off)].decode() == name:
            ordinal = struct.unpack_from("<H", data, off(ords) + 2 * i)[0]
            return struct.unpack_from("<I", data, off(funcs) + 4 * ordinal)[0]
    raise KeyError(name)


class EERam:
    def __init__(self, pid, exe_path):
        # VM_READ | QUERY_INFORMATION, plus VM_OPERATION | VM_WRITE for write() (teleport)
        self.handle = _k32.OpenProcess(0x0010 | 0x0400 | 0x0008 | 0x0020, False, pid)
        if not self.handle:
            raise OSError(ctypes.get_last_error(), "OpenProcess failed")
        base = self._module_base(exe_path)
        ptr = self._read_host(base + export_rva(exe_path, "EEmem"), 8)
        self.base = struct.unpack("<Q", ptr)[0]
        if not self.base:
            raise OSError("EEmem is 0 (emulator not started yet)")

    def _module_base(self, exe_path):
        mods = (wintypes.HMODULE * 1024)()
        needed = wintypes.DWORD()
        if not _psapi.EnumProcessModulesEx(self.handle, mods, ctypes.sizeof(mods), ctypes.byref(needed), 3):
            raise OSError(ctypes.get_last_error(), "EnumProcessModulesEx failed")
        want = exe_path.lower().replace("/", "\\")
        buf = ctypes.create_unicode_buffer(1024)
        for m in mods[:needed.value // ctypes.sizeof(wintypes.HMODULE)]:
            _psapi.GetModuleFileNameExW(self.handle, m, buf, 1024)
            if buf.value.lower() == want:
                return m
        raise OSError("module not found: " + exe_path)

    def _read_host(self, addr, size):
        buf = ctypes.create_string_buffer(size)
        got = ctypes.c_size_t()
        if not _k32.ReadProcessMemory(self.handle, ctypes.c_void_p(addr), buf, size, ctypes.byref(got)) \
                or got.value != size:
            raise OSError(ctypes.get_last_error(), "ReadProcessMemory failed at %x" % addr)
        return buf.raw

    def read(self, ps2_addr, size):
        a = ps2_addr & 0x1FFFFFFF
        if a + size > EE_SIZE:
            raise ValueError("outside EE RAM: %08x+%x" % (ps2_addr, size))
        return self._read_host(self.base + a, size)

    def read32(self, ps2_addr):
        return struct.unpack("<I", self.read(ps2_addr, 4))[0]

    def write(self, ps2_addr, data):
        a = ps2_addr & 0x1FFFFFFF
        if a + len(data) > EE_SIZE:
            raise ValueError("outside EE RAM: %08x+%x" % (ps2_addr, len(data)))
        done = ctypes.c_size_t()
        if not _k32.WriteProcessMemory(self.handle, ctypes.c_void_p(self.base + a), data, len(data), ctypes.byref(done))                 or done.value != len(data):
            raise OSError(ctypes.get_last_error(), "WriteProcessMemory failed at %x" % (self.base + a))

    def snapshot(self):
        return self.read(0, EE_SIZE)

    def close(self):
        if self.handle:
            _k32.CloseHandle(self.handle)
            self.handle = None
