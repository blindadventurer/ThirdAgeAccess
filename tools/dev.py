"""Claude's dev copy of PCSX2 (tools\\pcsx2_dev: muted, own memory cards, PINE slot 28012).

    dev.py start                 start the game in the dev copy (pid in tools\\dev.pid)
    dev.py stop
    dev.py key NAME [NAME...]    press keys in the dev window (down, up, left, right, cross,
                                 circle, square, triangle, start, select, l1, r1; waitN = sleep N s)
    dev.py shot OUT.png          capture the dev window
    dev.py save SLOT | load SLOT savestate through PINE
"""

import ctypes
import ctypes.wintypes as wt
import os
import struct
import subprocess
import sys
import time
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
PROJECT = os.path.dirname(HERE)
sys.path.insert(0, os.path.join(PROJECT, "companion"))
import pine  # noqa: E402

EXE = os.path.join(HERE, "pcsx2_dev", "pcsx2-qt.exe")
PID_FILE = os.path.join(HERE, "dev.pid")
SLOT = 28012
ISO = r"C:\Games\TheThirdAge\disc\Lord of the Rings, The - The Third Age (USA).iso"  # the PAL image is gone (2026-11-29); US = the port's addresses

user32 = ctypes.windll.user32
gdi32 = ctypes.windll.gdi32

# PCSX2 default Pad1 keyboard bindings (pcsx2\inis\PCSX2.ini [Pad1]).
VK = {"up": 0x26, "down": 0x28, "left": 0x25, "right": 0x27, "cross": ord("K"), "circle": ord("L"),
      "square": ord("J"), "triangle": ord("I"), "start": 0x0D, "select": 0x08, "l1": ord("Q"), "r1": ord("E"),
      "l2": ord("1"), "r2": ord("3"), "f8": 0x77,
      "lup": ord("W"), "ldown": ord("S"), "lleft": ord("A"), "lright": ord("D")}


def pid():
    return int(open(PID_FILE).read())


def windows(p):
    found = []

    @ctypes.WINFUNCTYPE(wt.BOOL, wt.HWND, wt.LPARAM)
    def cb(hwnd, _):
        q = wt.DWORD()
        user32.GetWindowThreadProcessId(hwnd, ctypes.byref(q))
        if q.value == p and user32.IsWindowVisible(hwnd):
            r = wt.RECT()
            user32.GetClientRect(hwnd, ctypes.byref(r))
            found.append((r.right * r.bottom, hwnd))
        return True

    user32.EnumWindows(cb, 0)
    return [h for _, h in sorted(found, reverse=True)]


def children(hwnd):
    out = []

    @ctypes.WINFUNCTYPE(wt.BOOL, wt.HWND, wt.LPARAM)
    def cb(h, _):
        out.append(h)
        return True

    user32.EnumChildWindows(hwnd, cb, 0)
    return out


def render_window(p):
    """The largest visible child of the main window (the game's display widget)."""
    main = windows(p)[0]
    best = (0, main)
    for h in children(main):
        if user32.IsWindowVisible(h):
            r = wt.RECT()
            user32.GetClientRect(h, ctypes.byref(r))
            best = max(best, (r.right * r.bottom, h))
    return best[1]


def english_layout(hwnd):
    """PCSX2 binds letter keys by the Qt key, which follows the window's keyboard layout: with the
    Russian layout K arrives as a Cyrillic letter and Cross never fires (2026-10-30). Switch this
    window to US English."""
    tid = user32.GetWindowThreadProcessId(hwnd, None)
    if user32.GetKeyboardLayout(tid) & 0xFFFF != 0x0409:
        user32.LoadKeyboardLayoutW.restype = ctypes.c_void_p
        hkl = user32.LoadKeyboardLayoutW("00000409", 0)
        user32.PostMessageW(hwnd, 0x0050, 0, ctypes.c_void_p(hkl))   # WM_INPUTLANGCHANGEREQUEST
        time.sleep(0.3)


def key(name, hold=0.12, p=None):
    vk = VK[name]
    hwnd = render_window(p or pid())
    english_layout(hwnd)
    scan = user32.MapVirtualKeyW(vk, 0)
    ext = 1 << 24 if vk in (0x25, 0x26, 0x27, 0x28) else 0
    user32.PostMessageW(hwnd, 0x0100, vk, 1 | (scan << 16) | ext)                         # WM_KEYDOWN
    time.sleep(hold)
    user32.PostMessageW(hwnd, 0x0101, vk, 1 | (scan << 16) | ext | (3 << 30))             # WM_KEYUP


def png(path, w, h, rows):
    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xffffffff)
    raw = b"".join(b"\0" + r for r in rows)
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
                + chunk(b"IDAT", zlib.compress(raw, 6)) + chunk(b"IEND", b""))


def shot(out, p=None):
    hwnd = windows(p or pid())[0]
    if user32.IsIconic(hwnd):
        user32.ShowWindow(hwnd, 4)  # SW_SHOWNOACTIVATE: un-minimise without taking focus
        time.sleep(0.5)
    r = wt.RECT()
    user32.GetClientRect(hwnd, ctypes.byref(r))
    w, h = r.right, r.bottom
    hdc = user32.GetDC(hwnd)
    mdc = gdi32.CreateCompatibleDC(hdc)
    bmp = gdi32.CreateCompatibleBitmap(hdc, w, h)
    gdi32.SelectObject(mdc, bmp)
    user32.PrintWindow(hwnd, mdc, 1 | 2)  # PW_CLIENTONLY | PW_RENDERFULLCONTENT

    class BIH(ctypes.Structure):
        _fields_ = [("biSize", wt.DWORD), ("biWidth", wt.LONG), ("biHeight", wt.LONG), ("biPlanes", wt.WORD),
                    ("biBitCount", wt.WORD), ("biCompression", wt.DWORD), ("biSizeImage", wt.DWORD),
                    ("biXPelsPerMeter", wt.LONG), ("biYPelsPerMeter", wt.LONG), ("biClrUsed", wt.DWORD),
                    ("biClrImportant", wt.DWORD)]

    bih = BIH(ctypes.sizeof(BIH), w, -h, 1, 32, 0, 0, 0, 0, 0, 0)
    buf = ctypes.create_string_buffer(w * h * 4)
    gdi32.GetDIBits(mdc, bmp, 0, h, buf, ctypes.byref(bih), 0)
    gdi32.DeleteObject(bmp)
    gdi32.DeleteDC(mdc)
    user32.ReleaseDC(hwnd, hdc)
    raw = buf.raw
    rows = []
    for y in range(h):
        line = raw[y * w * 4:(y + 1) * w * 4]
        row = bytearray(w * 3)
        row[0::3] = line[2::4]
        row[1::3] = line[1::4]
        row[2::3] = line[0::4]
        rows.append(bytes(row))
    png(out, w, h, rows)
    return w, h


def start():
    proc = subprocess.Popen([EXE, "-batch", "-fastboot", "--", ISO], cwd=os.path.dirname(EXE))
    open(PID_FILE, "w").write(str(proc.pid))
    for _ in range(60):
        try:
            pn = pine.Pine(SLOT)
            if pn.read32(0x00110008) == 0x3C02003A:
                pn.close()
                break
            pn.close()
        except Exception:
            pass
        time.sleep(0.5)
    print("started", proc.pid)


def stop():
    if os.path.exists(PID_FILE):
        subprocess.run(["taskkill", "/F", "/PID", str(pid())], capture_output=True)
        os.remove(PID_FILE)


def main():
    cmd = sys.argv[1]
    if cmd == "start":
        start()
    elif cmd == "stop":
        stop()
    elif cmd == "key":
        for name in sys.argv[2:]:
            if name.startswith("wait"):
                time.sleep(float(name[4:]))
            else:
                key(name)
                time.sleep(0.6)
    elif cmd == "shot":
        print(shot(sys.argv[2]))
    elif cmd in ("save", "load"):
        pn = pine.Pine(SLOT)
        (pn.save_state if cmd == "save" else pn.load_state)(int(sys.argv[2]))
        time.sleep(1.5)
        pn.close()


if __name__ == "__main__":
    main()
