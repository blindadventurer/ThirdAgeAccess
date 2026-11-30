"""goto.py X Z [STOP]: steer the dev copy's hero to (X, Z) with the left-stick keys (W A S D),
reading the hero position at 0x003D0AB0. Learns which way each key moves the hero from the
movement it causes (the controls follow the camera), stops within STOP metres (default 1.5)."""
import ctypes, math, struct, sys, time
import dev, snap

u = ctypes.windll.user32
POS = 0x003D0AB0
COMBOS = [("lup",), ("lup", "lright"), ("lright",), ("ldown", "lright"), ("ldown",), ("ldown", "lleft"), ("lleft",), ("lup", "lleft")]

def pos(ee):
    x, y, z = struct.unpack("<3f", ee.read(POS, 12))
    return x, y, z

def press(keys, down):
    hwnd = dev.render_window(dev.pid())
    for k in keys:
        vk = dev.VK[k]; sc = u.MapVirtualKeyW(vk, 0)
        u.PostMessageW(hwnd, 0x0100 if down else 0x0101, vk, 1 | (sc << 16) | ((3 << 30) if not down else 0))

def step(ee, keys, t):
    a = pos(ee); press(keys, True); time.sleep(t); press(keys, False); time.sleep(0.15); b = pos(ee)
    return b[0] - a[0], b[2] - a[2]

# Each key combination moves the hero at a fixed angle from the camera's forward direction
# (heading = atan2(x, z)): right is forward turned by -90 degrees (dev test 2026-10-30).
OFFSET = {("lup",): 0, ("lup", "lright"): -45, ("lright",): -90, ("ldown", "lright"): -135, ("ldown",): 180,
          ("ldown", "lleft"): 135, ("lleft",): 90, ("lup", "lleft"): 45}

def wrap(a):
    return (a + 180) % 360 - 180

def main():
    tx, tz = float(sys.argv[1]), float(sys.argv[2]); stop = float(sys.argv[3]) if len(sys.argv) > 3 else 1.5
    ee = snap.ee(); dev.english_layout(dev.render_window(dev.pid()))
    mv = step(ee, ("lup",), 0.3)
    cam = math.degrees(math.atan2(mv[0], mv[1]))
    stuck = 0
    for i in range(300):
        x, y, z = pos(ee); dx, dz = tx - x, tz - z; d = math.hypot(dx, dz)
        if d < stop:
            print("arrived d=%.2f pos %.1f %.1f %.1f" % (d, x, y, z)); return
        want = math.degrees(math.atan2(dx, dz))
        if stuck >= 2:
            want += 90 if (stuck // 2) % 2 else -90      # slide along the obstacle
        combo = min(COMBOS, key=lambda c: abs(wrap(cam + OFFSET[c] - want)))
        mv = step(ee, combo, 0.25 if d > 4 else 0.1)
        moved = math.hypot(*mv)
        if moved > 0.1:
            cam = wrap(math.degrees(math.atan2(mv[0], mv[1])) - OFFSET[combo])
            stuck = max(0, stuck - 1) if stuck < 2 else stuck - 1
        else:
            stuck += 1
        print("d=%.1f want=%.0f cam=%.0f keys=%s moved=%.2f" % (d, want, cam, "+".join(combo), moved))
        if stuck >= 12:
            print("stuck at %.1f %.1f %.1f" % (x, y, z)); return
    print("gave up")

if __name__ == "__main__":
    main()
