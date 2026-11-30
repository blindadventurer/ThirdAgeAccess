"""gridprobe.py: replay mod\\src\\collnav.cpp's grid on a RAM dump and print where walking connects or breaks.

  python -I tools\\gridprobe.py RAM.bin X0 Z0 X1 Z1 SX SY SZ [--walls up|off]
Builds floors (ny >= 0.3, 0.3 m margin) and local wall spans (steep triangles sampled every 0.25 m) for the window,
floods from the start (SX SY SZ) with the planner's rules (next floor within 0.7 m, a wall blocks when its local span
covers y + 0.65 .. y + 1.7), and prints a map, one character per 0.5 m cell (north = up = larger z):
  '.' no floor   'o' floor not reached   '#' floor reached   'W' floor blocked only by a wall   'S' start
"""
import collections
import math
import sys

import numpy as np

K_CELL, K_STEP, K_LO, K_HI, K_MARGIN = 0.5, 0.7, 0.65, 1.7, 0.3
WALL_R = float(sys.argv[sys.argv.index('--wallr') + 1]) if '--wallr' in sys.argv else 0.27

exec(open(__file__.replace('gridprobe.py', 'subparts.py'), encoding='utf-8').read().split('for path in sys.argv')[0])


def main():
    ram = open(sys.argv[1], 'rb').read()
    x0, z0, x1, z1, sx, sy, sz = (float(v) for v in sys.argv[2:9])
    walls_on = '--walls' not in sys.argv or sys.argv[sys.argv.index('--walls') + 1] != 'off'
    x0, z0 = math.floor(x0 / K_CELL) * K_CELL, math.floor(z0 / K_CELL) * K_CELL
    w, h = int((x1 - x0) / K_CELL) + 1, int((z1 - z0) / K_CELL) + 1
    floors = collections.defaultdict(list)
    walls = collections.defaultdict(list)
    for at, vb, nv, ib, nt, lo, hi in subparts(ram):
        v = np.frombuffer(ram, dtype='<f4', count=nv * 3, offset=vb).reshape(-1, 3)
        idx = np.frombuffer(ram, dtype='<u2', count=nt * 3, offset=ib).reshape(-1, 3)
        for t in idx:
            q = v[t].astype(float)
            if q[:, 0].max() < x0 or q[:, 0].min() > x0 + w * K_CELL or q[:, 2].max() < z0 or q[:, 2].min() > z0 + h * K_CELL:
                continue
            n = np.cross(q[1] - q[0], q[2] - q[0])
            ln = np.linalg.norm(n)
            if ln < 1e-9:
                continue
            if abs(n[1]) / ln >= 0.3:
                (ax, ay, az), (bx, by, bz), (cx, cy, cz) = q
                area = (bx - ax) * (cz - az) - (bz - az) * (cx - ax)
                if abs(area) < 1e-6:
                    continue
                sg = 1 if area > 0 else -1
                den = (bz - cz) * (ax - cx) + (cx - bx) * (az - cz)
                for j in range(max(0, int((q[:, 2].min() - K_MARGIN - z0) / K_CELL)), min(h - 1, int((q[:, 2].max() + K_MARGIN - z0) / K_CELL)) + 1):
                    for i in range(max(0, int((q[:, 0].min() - K_MARGIN - x0) / K_CELL)), min(w - 1, int((q[:, 0].max() + K_MARGIN - x0) / K_CELL)) + 1):
                        px, pz = x0 + (i + 0.5) * K_CELL, z0 + (j + 0.5) * K_CELL
                        ok = True
                        for e0, e1 in (((ax, az), (bx, bz)), ((bx, bz), (cx, cz)), ((cx, cz), (ax, az))):
                            dx, dz = e1[0] - e0[0], e1[1] - e0[1]
                            l = math.hypot(dx, dz)
                            if l < 1e-6 or sg * (dx * (pz - e0[1]) - dz * (px - e0[0])) / l < -K_MARGIN:
                                ok = False
                                break
                        if not ok:
                            continue
                        l1 = ((bz - cz) * (px - cx) + (cx - bx) * (pz - cz)) / den
                        l2 = ((cz - az) * (px - cx) + (ax - cx) * (pz - cz)) / den
                        y = l1 * ay + l2 * by + (1 - l1 - l2) * cy
                        if all(abs(f - y) >= 0.15 for f in floors[(j, i)]):
                            floors[(j, i)].append(y)
            else:
                length = max(np.linalg.norm(q[(k + 1) % 3] - q[k]) for k in range(3))
                nn = min(1000, int(length / 0.1) + 1)
                local = {}
                for ka in range(nn + 1):
                    for kb in range(nn + 1 - ka):
                        p = q[0] + ka / nn * (q[1] - q[0]) + kb / nn * (q[2] - q[0])
                        cj, ci = int(math.floor((p[2] - z0) / K_CELL)), int(math.floor((p[0] - x0) / K_CELL))
                        for dj in (-1, 0, 1):
                            for di in (-1, 0, 1):
                                c = (cj + dj, ci + di)
                                if not (0 <= c[0] < h and 0 <= c[1] < w):
                                    continue
                                if math.hypot(p[0] - (x0 + (c[1] + 0.5) * K_CELL), p[2] - (z0 + (c[0] + 0.5) * K_CELL)) > WALL_R:
                                    continue
                                lo, hi = local.get(c, (p[1], p[1]))
                                local[c] = (min(lo, p[1]), max(hi, p[1]))
                for c, span in local.items():
                    walls[c].append(span)

    def blocked(c, y):
        return walls_on and any(lo < y + K_HI and hi > y + K_LO for lo, hi in walls.get(c, ()))

    s = (int((sz - z0) / K_CELL), int((sx - x0) / K_CELL))
    sy0 = min(floors.get(s, [1e9]), key=lambda f: abs(f - sy))
    seen = {s: sy0}
    wallonly = set()
    queue = collections.deque([s])
    while queue:
        u = queue.popleft()
        y = seen[u]
        for dj in (-1, 0, 1):
            for di in (-1, 0, 1):
                v = (u[0] + dj, u[1] + di)
                if v == u or v in seen or not (0 <= v[0] < h and 0 <= v[1] < w):
                    continue
                cand = [f for f in floors.get(v, ()) if abs(f - y) <= K_STEP]
                if not cand:
                    continue
                f = max(cand)  # the highest floor within a step (as collnav.cpp)
                if blocked(v, f):
                    wallonly.add(v)
                    continue
                seen[v] = f
                queue.append(v)
    for j in range(h - 1, -1, -1):
        row = []
        for i in range(w):
            c = (j, i)
            row.append('S' if c == s else '#' if c in seen else 'W' if c in wallonly else 'o' if c in floors else '.')
        print('%7.1f ' % (z0 + j * K_CELL) + ''.join(row))
    print('x from %.1f, 0.5 m per char; %d cells reached' % (x0, len(seen)))


main()
