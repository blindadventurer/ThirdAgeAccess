"""The mod's keys, caught by a low-level keyboard hook while a PCSX2 window has the focus.

A claimed key never reaches PCSX2 (the hook returns 1), its release neither. The hook only puts
the action on a queue; a worker thread does the memory reads and the speech, so the hook returns
at once (Windows drops a hook that is slow). Every action is quick: anything that takes seconds
(autowalk, teleport) runs in a thread of its own, or the keys after it would wait (player test
2026-10-30: turning the camera held the queue up to 12 s, then the queued keys spoke all at once). PCSX2 2.8.2 binds none of these keys
(pcsx2\\inis\\PCSX2.ini [Hotkeys] and [Pad1], checked 2026-10-30).
"""

import ctypes
import queue
import threading
from ctypes import wintypes

WH_KEYBOARD_LL = 13
WM_KEYDOWN, WM_KEYUP, WM_SYSKEYDOWN, WM_SYSKEYUP = 0x0100, 0x0101, 0x0104, 0x0105

CLAIMS = {0x22: "next", 0x21: "prev", 0x24: "repeat", 0x23: "walk", 0x2E: "status", 0x7B: "dump"}
# PageDown, PageUp, Home, End (autowalk), Delete, F12. Never Insert or Caps Lock: NVDA's modifier keys.
CTRL_CLAIMS = {0x22: "cat_next", 0x21: "cat_prev", 0x23: "teleport", 0x24: "back"}   # Ctrl+PageDown/PageUp/End/Home
MODIFIERS = (0x10, 0x11, 0x12, 0x5B, 0x5C)                          # Shift, Ctrl, Alt, Win
OTHER_THAN_CTRL = (0x10, 0x12, 0x5B, 0x5C)

user32 = ctypes.WinDLL("user32", use_last_error=True)
kernel32 = ctypes.WinDLL("kernel32", use_last_error=True)
LRESULT = ctypes.c_ssize_t


class KBDLLHOOKSTRUCT(ctypes.Structure):
    _fields_ = [("vkCode", wintypes.DWORD), ("scanCode", wintypes.DWORD), ("flags", wintypes.DWORD),
                ("time", wintypes.DWORD), ("dwExtraInfo", ctypes.c_size_t)]


HOOKPROC = ctypes.WINFUNCTYPE(LRESULT, ctypes.c_int, wintypes.WPARAM, wintypes.LPARAM)
user32.SetWindowsHookExW.argtypes = (ctypes.c_int, HOOKPROC, wintypes.HINSTANCE, wintypes.DWORD)
user32.SetWindowsHookExW.restype = wintypes.HHOOK
user32.CallNextHookEx.argtypes = (wintypes.HHOOK, ctypes.c_int, wintypes.WPARAM, wintypes.LPARAM)
user32.CallNextHookEx.restype = LRESULT
user32.GetForegroundWindow.restype = wintypes.HWND
user32.GetWindowThreadProcessId.argtypes = (wintypes.HWND, ctypes.POINTER(wintypes.DWORD))
user32.GetAsyncKeyState.restype = ctypes.c_short
kernel32.GetModuleHandleW.restype = wintypes.HMODULE


class KeyHook:
    def __init__(self, pid, handler, log, observer=None):
        self.pid = pid
        self.handler = handler
        self.observer = observer      # called (cheaply) on every other key pressed in PCSX2
        self.log = log
        self.actions = queue.Queue()
        self.swallowed = set()
        self._proc = HOOKPROC(self._hook)     # keep a reference: Windows calls it
        threading.Thread(target=self._pump, name="keyhook", daemon=True).start()
        threading.Thread(target=self._work, name="keys", daemon=True).start()

    def _focused(self):
        q = wintypes.DWORD()
        user32.GetWindowThreadProcessId(user32.GetForegroundWindow(), ctypes.byref(q))
        return q.value == self.pid

    def _hook(self, code, wparam, lparam):
        if code == 0:
            k = ctypes.cast(lparam, ctypes.POINTER(KBDLLHOOKSTRUCT)).contents
            vk = k.vkCode
            if vk not in CLAIMS and self.observer and wparam in (WM_KEYDOWN, WM_SYSKEYDOWN) and self._focused():
                self.observer(vk)
            if vk in CLAIMS:
                if wparam in (WM_KEYUP, WM_SYSKEYUP):
                    if vk in self.swallowed:
                        self.swallowed.discard(vk)
                        return 1
                elif wparam in (WM_KEYDOWN, WM_SYSKEYDOWN) and self._focused():
                    held = lambda keys: any(user32.GetAsyncKeyState(m) & 0x8000 for m in keys)
                    action = None
                    if not held(MODIFIERS):
                        action = CLAIMS[vk]
                    elif vk in CTRL_CLAIMS and held((0x11,)) and not held(OTHER_THAN_CTRL):
                        action = CTRL_CLAIMS[vk]
                    if action:
                        if vk not in self.swallowed:          # auto-repeat while held: one action
                            self.actions.put(action)
                        self.swallowed.add(vk)
                        return 1
        return user32.CallNextHookEx(None, code, wparam, lparam)

    def _pump(self):
        hook = user32.SetWindowsHookExW(WH_KEYBOARD_LL, self._proc, kernel32.GetModuleHandleW(None), 0)
        if not hook:
            self.log("KEYS hook failed: error %d" % ctypes.get_last_error())
            return
        self.log("KEYS hook installed (PageDown next, PageUp previous, Home repeat, End walk, Delete party, F12 dump, Ctrl+PageDown/PageUp category, Ctrl+End teleport, Ctrl+Home back)")
        msg = wintypes.MSG()
        while user32.GetMessageW(ctypes.byref(msg), None, 0, 0) > 0:
            user32.TranslateMessage(ctypes.byref(msg))
            user32.DispatchMessageW(ctypes.byref(msg))

    def _work(self):
        while True:
            action = self.actions.get()
            try:
                self.handler(action)
            except Exception as e:
                import traceback
                self.log("KEYS action %s failed: %r\n%s" % (action, e, traceback.format_exc()))
