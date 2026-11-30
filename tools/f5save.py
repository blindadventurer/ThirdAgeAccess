r"""f5save.py: press F5 in the hidden TEST copy's window (the port saves a state to %APPDATA%\TLOTR_TTA_Recomp\states\slot0.state)
and copy it to the path given.   python -I tools\f5save.py OUT.state
"""
import ctypes
import ctypes.wintypes as w
import os
import shutil
import subprocess
import sys
import time

u = ctypes.windll.user32
SLOT = os.path.join(os.environ['APPDATA'], 'TLOTR_TTA_Recomp', 'states', 'slot0.state')
out = subprocess.run(['powershell', '-NoProfile', '-Command',
                      "(Get-Process tta | Where-Object { $_.Path -like '*game_test*' }).Id"], capture_output=True, text=True)
pid = int(out.stdout.split()[0])
hw = []


@ctypes.WINFUNCTYPE(ctypes.c_bool, w.HWND, w.LPARAM)
def cb(h, _):
    p = w.DWORD()
    u.GetWindowThreadProcessId(h, ctypes.byref(p))
    c = ctypes.create_unicode_buffer(64)
    u.GetClassNameW(h, c, 64)
    if p.value == pid and c.value == 'SDL_app':
        hw.append(h)
    return True


u.EnumWindows(cb, 0)
before = os.path.getmtime(SLOT) if os.path.exists(SLOT) else 0
sc = u.MapVirtualKeyW(0x74, 0)
u.PostMessageW(hw[0], 0x0100, 0x74, 1 | (sc << 16))
time.sleep(0.1)
u.PostMessageW(hw[0], 0x0101, 0x74, 1 | (sc << 16) | (3 << 30))
for _ in range(50):
    time.sleep(0.2)
    if os.path.exists(SLOT) and os.path.getmtime(SLOT) > before:
        time.sleep(0.5)
        shutil.copy2(SLOT, sys.argv[1])
        print('saved', sys.argv[1])
        break
else:
    print('no new state')
