"""collnav.py: path finding over the game's collision meshes, from a RAM dump (prototype of the mod's C++ version).

  python -I tools\\collnav.py RAM.bin X Z  GX GZ [HERO_Y]

Collision meshes: Havok mesh subparts in RAM {vertex base, 12, vertex count, index base, 1, 6, triangle count}
(NOTEBOOK: Collision meshes in RAM). A 0.5 m grid; each cell keeps every floor height (triangles whose normal is
within 53 degrees of up) and the height ranges of the steep triangles (walls) crossing it. The walker moves between
neighbouring cells on floors within a step (0.7 m) where no wall stands in the body's height (floor + 0.3 .. + 1.7);
walls are widened by one cell for the hero's width. Prints the path and an ASCII map (S start, G goal, o path,
# wall at the walker's height, . floor).
"""
import heapq
import math
import struct
import sys

import numpy as np

CELL = 0.5
STEP = 0.7
BODY = (0.3, 1.7)


def meshes(d):
    w = np.frombuffer(d, dtype='<u4')
    valid = lambda a: 0x100000 <= a < 0x2000000
    idx = np.where((w[1:-6] == 12) & (w[4:-3] == 1) & (w[5:-2] == 6))[0]
    out = []
    for i in idx:
        vb, st, nv, ib, _, _, nt = [int(x) for x in w[i:i + 7]]
        if valid(vb) and valid(ib) and 3 <= nv <= 65536 and 1 <= nt <= 200000:
            V = np.frombuffer(d, dtype='<f4', count=nv * 3, offset=vb & 0x1ffffff).reshape(-1, 3)
            T = np.frombuffer(d, dtype='<u2', count=nt * 3, offset=ib & 0x1ffffff).reshape(-1, 3)
            if T.max() < nv and np.isfinite(V).all():
                out.append(V[T])
    return np.concatenate(out) if out else np.zeros((0, 3, 3), np.float32)


def build(P, x0, z0, W, H):
    floors = [[[] for _ in range(W)] for _ in range(H)]
    walls = [[[] for _ in range(W)] for _ in range(H)]
    n = np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0])
    ny = np.abs(n[:, 1]) / (np.linalg.norm(n, axis=1) + 1e-9)
    for t, up in zip(P, ny):
        if t[:, 0].max() < x0 or t[:, 0].min() > x0 + W * CELL or t[:, 2].max() < z0 or t[:, 2].min() > z0 + H * CELL:
            continue
        if up >= 0.6:
            (ax, ay, az), (bx, by, bz), (cx, cy, cz) = t
            den = (bz - cz) * (ax - cx) + (cx - bx) * (az - cz)
            if abs(den) < 1e-9:
                continue
            i0, i1 = max(0, int((t[:, 0].min() - x0) / CELL)), min(W - 1, int((t[:, 0].max() - x0) / CELL))
            j0, j1 = max(0, int((t[:, 2].min() - z0) / CELL)), min(H - 1, int((t[:, 2].max() - z0) / CELL))
            for j in range(j0, j1 + 1):
                pz = z0 + (j + 0.5) * CELL
                for i in range(i0, i1 + 1):
                    px = x0 + (i + 0.5) * CELL
                    l1 = ((bz - cz) * (px - cx) + (cx - bx) * (pz - cz)) / den
                    l2 = ((cz - az) * (px - cx) + (ax - cx) * (pz - cz)) / den
                    l3 = 1 - l1 - l2
                    if l1 >= -1e-4 and l2 >= -1e-4 and l3 >= -1e-4:
                        floors[j][i].append(l1 * ay + l2 * by + l3 * cy)
        else:
            lo, hi = float(t[:, 1].min()), float(t[:, 1].max())
            for a, b in ((0, 1), (1, 2), (2, 0)):
                ax, az, bx, bz = t[a, 0], t[a, 2], t[b, 0], t[b, 2]
                steps = max(1, int(math.hypot(bx - ax, bz - az) / (CELL / 3)))
                for k in range(steps + 1):
                    px, pz = ax + (bx - ax) * k / steps, az + (bz - az) * k / steps
                    i, j = int((px - x0) / CELL), int((pz - z0) / CELL)
                    for dj in (-1, 0, 1):        # widened by a cell: the hero's width
                        for di in (-1, 0, 1):
                            if 0 <= j + dj < H and 0 <= i + di < W:
                                walls[j + dj][i + di].append((lo, hi))
    return floors, walls


def blocked(walls, j, i, y):
    return any(lo < y + BODY[1] and hi > y + BODY[0] for lo, hi in walls[j][i])


def route(floors, walls, s, sy, g, gy):
    def floor_near(j, i, y):
        best = None
        for f in floors[j][i]:
            if abs(f - y) <= STEP and (best is None or abs(f - y) < abs(best - y)):
                best = f
        return best
    f0 = floor_near(*s, sy + 0.0) or (min(floors[s[0]][s[1]], key=lambda f: abs(f - sy)) if floors[s[0]][s[1]] else None)
    if f0 is None:
        return None
    start = (s[0], s[1], round(f0, 1))
    dist, came, pq = {start: 0.0}, {}, [(0.0, start, f0)]
    H, W = len(floors), len(floors[0])
    while pq:
        c, u, y = heapq.heappop(pq)
        if abs(u[0] - g[0]) <= 3 and abs(u[1] - g[1]) <= 3 and abs(y - gy) < 2.5:  # within 1.5 m: the object stands at a wall
            path = [(u[0], u[1], y)]
            while u in came:
                u, y = came[u]
                path.append((u[0], u[1], y))
            return path[::-1]
        if c > dist.get(u, 1e18):
            continue
        for dj in (-1, 0, 1):
            for di in (-1, 0, 1):
                if not dj and not di:
                    continue
                j, i = u[0] + dj, u[1] + di
                if not (0 <= j < H and 0 <= i < W):
                    continue
                f = floor_near(j, i, y)
                if f is None or blocked(walls, j, i, f):
                    continue
                v = (j, i, round(f, 1))
                nc = c + math.hypot(dj, di) * CELL + abs(f - y)
                if nc < dist.get(v, 1e18):
                    dist[v] = nc
                    came[v] = (u, y)
                    heapq.heappush(pq, (nc, v, f))
    return None


def main():
    d = open(sys.argv[1], 'rb').read()
    sx, sz, gx, gz = map(float, sys.argv[2:6])
    sy = float(sys.argv[6]) if len(sys.argv) > 6 else None
    P = meshes(d)
    pad = float(sys.argv[7]) if len(sys.argv) > 7 else 30
    x0, z0 = min(sx, gx) - pad, min(sz, gz) - pad
    W, H = int((abs(gx - sx) + 2 * pad) / CELL), int((abs(gz - sz) + 2 * pad) / CELL)
    floors, walls = build(P, x0, z0, W, H)
    s = (int((sz - z0) / CELL), int((sx - x0) / CELL))
    g = (int((gz - z0) / CELL), int((gx - x0) / CELL))
    if sy is None:
        sy = min(floors[s[0]][s[1]]) if floors[s[0]][s[1]] else 0
    print('floors at start', [round(f, 1) for f in floors[s[0]][s[1]]], 'at goal', [round(f, 1) for f in floors[g[0]][g[1]]])
    gy = min(floors[g[0]][g[1]], key=lambda f: abs(f - sy)) if floors[g[0]][g[1]] else sy
    path = route(floors, walls, s, sy, g, gy)
    print('path:', 'none' if not path else '%d cells, %.1f m' % (len(path), len(path) * CELL))
    if path:
        for k in range(0, len(path), 10):
            j, i, y = path[k]
            print('  %.1f %.1f %.1f' % (x0 + (i + 0.5) * CELL, y, z0 + (j + 0.5) * CELL))
    if '--nomap' in sys.argv:
        return
    on = {(p[0], p[1]) for p in path or []}
    for j in range(H - 1, -1, -2):
        row = ''
        for i in range(W):
            y = sy
            if (j, i) == s:
                row += 'S'
            elif (j, i) == g:
                row += 'G'
            elif (j, i) in on:
                row += 'o'
            elif not floors[j][i]:
                row += ' '
            elif blocked(walls, j, i, min(floors[j][i], key=lambda f: abs(f - y))):
                row += '#'
            else:
                row += '.'
        print(row)


if __name__ == '__main__':
    main()
