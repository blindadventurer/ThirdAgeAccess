"""posfind.py: snapshots while the hero stands and walks (left stick W / S held), then
float cells that stay still while standing and move the same way on both forward walks
and back on the backward walk. Prints candidates grouped by 16-byte block."""
import sys, time
import numpy as np
import dev, snap

def hold(k, t):
    import ctypes
    vk = dev.VK[k]; hwnd = dev.render_window(dev.pid()); dev.english_layout(hwnd)
    u = ctypes.windll.user32; sc = u.MapVirtualKeyW(vk, 0)
    u.PostMessageW(hwnd, 0x0100, vk, 1 | (sc << 16))
    time.sleep(t)
    u.PostMessageW(hwnd, 0x0101, vk, 1 | (sc << 16) | (3 << 30))
    time.sleep(0.8)

def f(name):
    return np.frombuffer(snap.snap(name), dtype="<f4")[:0x2000000 // 4]

s = [f("pos_0")]; time.sleep(0.5); s.append(f("pos_1"))
hold("lup", 1.2); s.append(f("pos_2")); time.sleep(0.5); s.append(f("pos_3"))
hold("lup", 1.2); s.append(f("pos_4"))
hold("ldown", 1.2); s.append(f("pos_5"))
with np.errstate(all="ignore"):
    ok = np.ones(len(s[0]), bool)
    for a in s:
        ok &= np.isfinite(a) & (np.abs(a) < 1e6)
    ok &= s[0] == s[1]
    ok &= s[2] == s[3]
    d1 = s[2] - s[1]; d2 = s[4] - s[3]; d3 = s[5] - s[4]
    ok &= np.abs(d1) > 0.05
    ok &= np.sign(d1) == np.sign(d2)
    ok &= np.sign(d3) == -np.sign(d2)
    ok &= np.abs(d2 / d1 - 1) < 0.5
idx = np.nonzero(ok)[0]
print(len(idx), "cells")
for i in idx[:200]:
    print("%08x  %10.3f %10.3f %10.3f %10.3f  d1=%.3f d2=%.3f d3=%.3f" % (i * 4, s[1][i], s[2][i], s[4][i], s[5][i], d1[i], d2[i], d3[i]))
