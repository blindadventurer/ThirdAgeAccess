r"""reachcheck.py: which significant places of a level the hero can walk to over its whole collision (mod\maps\*.coll),
with the planner's rules (collnav.cpp: 0.5 m cells, floors with |ny| >= 0.3, a step of 0.7 m, a wall blocks when it
crosses y + 0.65 .. y + 1.7 over the floor).

  python -I tools\reachcheck.py KEY [--seeds all|start] [--list]
Seeds: the player start (class 5100) and, with "all" (default), every save point (class 34, *gamesave*) and every
PIW (class 2100: where the level's teleports put the hero, SendMsg 7/71 in the level script). Significant: chests and
save points (class 34), quest markers (class 0, *Blinky*), story triggers (class 2800 without Cam/IGC/VFX/AT_/Bank/
Audio), placements PIW. Prints the counts and the places not reached (with the nearest reached cell's distance).
"""
import collections
import math
import os
import struct
import sys
import time

import numpy as np

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CELL, STEP, LO, HI = 0.5, float(sys.argv[sys.argv.index('--step') + 1]) if '--step' in sys.argv else 0.7, 0.65, 1.7


def load_coll(path):
    b = open(path, 'rb').read()
    assert b[:4] == b'TCOL'
    n = struct.unpack_from('<I', b, 8)[0]
    o, tris = 12, []
    for _ in range(n):
        nv, nt = struct.unpack_from('<II', b, o)
        o += 8
        v = np.frombuffer(b, '<f4', nv * 3, o).reshape(-1, 3).astype(np.float64)
        o += nv * 12
        ix = np.frombuffer(b, '<u2', nt * 3, o).reshape(-1, 3)
        o += nt * 6 + (2 if (nt * 6) % 4 else 0)
        ok = (ix < nv).all(1)
        tris.append(v[ix[ok]])
    return np.concatenate(tris) if tris else np.zeros((0, 3, 3))


def sample(tris, spacing):
    """Points over each triangle about `spacing` apart: (points, triangle index)."""
    pts, owner = [], []
    for k, q in enumerate(tris):
        L = max(np.linalg.norm(q[1] - q[0]), np.linalg.norm(q[2] - q[1]), np.linalg.norm(q[0] - q[2]))
        n = min(400, int(L / spacing) + 1)
        a, c = np.meshgrid(np.arange(n + 1), np.arange(n + 1), indexing='ij')
        m = a + c <= n
        a, c = a[m] / n, c[m] / n
        p = q[0] + a[:, None] * (q[1] - q[0]) + c[:, None] * (q[2] - q[0])
        pts.append(p)
        owner.append(np.full(len(p), k))
    return np.concatenate(pts), np.concatenate(owner)


def main():
    key = sys.argv[1]
    seeds_mode = sys.argv[sys.argv.index('--seeds') + 1] if '--seeds' in sys.argv else 'all'
    t0 = time.time()
    tris = load_coll(os.path.join(ROOT, 'mod', 'maps', key + '.coll'))
    ents = []
    for line in open(os.path.join(ROOT, 'mod', 'maps', key + '.ents'), encoding='utf-8'):
        n, i, c, x, y, z = line.rstrip('\n').split('\t')
        ents.append((n, int(i), int(c), float(x), float(y), float(z)))
    # the level's own ground only: battle arenas float hundreds of metres up (y 400+ in Moria) or far off
    nrm = np.cross(tris[:, 1] - tris[:, 0], tris[:, 2] - tris[:, 0])
    ln = np.linalg.norm(nrm, axis=1)
    good = ln > 1e-9
    tris, nrm, ln = tris[good], nrm[good], ln[good]
    floor = np.abs(nrm[:, 1]) / ln >= 0.3
    x0, z0 = tris[:, :, 0].min() - 2, tris[:, :, 2].min() - 2
    W = int((tris[:, :, 0].max() + 2 - x0) / CELL) + 1
    fp, _ = sample(tris[floor], 0.25)
    wp, _ = sample(tris[~floor], 0.2)
    fc = ((fp[:, 2] - z0) // CELL).astype(np.int64) * W + ((fp[:, 0] - x0) // CELL).astype(np.int64)
    wc = ((wp[:, 2] - z0) // CELL).astype(np.int64) * W + ((wp[:, 0] - x0) // CELL).astype(np.int64)
    floors = collections.defaultdict(list)
    for c, y in zip(fc.tolist(), np.round(fp[:, 1], 1).tolist()):
        lst = floors[c]
        if all(abs(f - y) >= 0.15 for f in lst):
            lst.append(y)
    walls = collections.defaultdict(list)
    for c, y in zip(wc.tolist(), wp[:, 1].tolist()):
        walls[c].append(y)
    for c in walls:
        walls[c].sort()
    print('%s: %d triangles, %d floor cells, %d wall cells, %.0f s' % (key, len(tris), len(floors), len(walls),
                                                                     time.time() - t0), flush=True)

    import bisect

    def blocked(c, f):
        w = walls.get(c)
        if not w:
            return False
        k = bisect.bisect_right(w, f + LO)
        return k < len(w) and w[k] < f + HI

    def cell(x, z):
        return int((z - z0) // CELL) * W + int((x - x0) // CELL)

    def seed_floor(x, y, z):
        best = None
        for dj in (-2, -1, 0, 1, 2):
            for di in (-2, -1, 0, 1, 2):
                c = cell(x + di * CELL, z + dj * CELL)
                for f in floors.get(c, ()):
                    if -3.0 <= y - f <= 3.0 and (best is None or abs(f - y) < abs(best[1] - y)):
                        best = (c, f)
        return best

    seeds = []
    for n, i, c, x, y, z in ents:
        if c == 5100 or (seeds_mode == 'all' and (c == 2100 or (c == 34 and 'gamesave' in n.lower()))):
            s = seed_floor(x, y, z)
            if s:
                seeds.append(s)
    seen = {}
    q = collections.deque()
    for c, f in seeds:
        if c not in seen:
            seen[c] = [f]
            q.append((c, f))
    def flood():
        while q:
            u, y = q.popleft()
            uj, ui = divmod(u, W)
            for dj in (-1, 0, 1):
                for di in (-1, 0, 1):
                    if not dj and not di:
                        continue
                    v = (uj + dj) * W + ui + di
                    cand = [f for f in floors.get(v, ()) if abs(f - y) <= STEP]
                    if not cand:
                        continue
                    f = max(cand)
                    got = seen.get(v)
                    if got is not None and any(abs(g - f) < 0.3 for g in got):
                        continue
                    if blocked(v, f):
                        continue
                    seen.setdefault(v, []).append(f)
                    q.append((v, f))

    def reached(x, y, z, above=4.0):
        for dj in (-3, -2, -1, 0, 1, 2, 3):
            for di in (-3, -2, -1, 0, 1, 2, 3):
                for f in seen.get(cell(x + di * CELL, z + dj * CELL), ()):
                    if -1.0 <= y - f <= above:
                        return True
        return False

    # the level's teleports (tools\levellinks.py): a reached trigger puts the hero on its placement
    links = []
    lp = os.path.join(ROOT, 'mod', 'maps', key + '.links')
    if os.path.exists(lp) and '--nolinks' not in sys.argv:
        for line in open(lp, encoding='utf-8'):
            t = line.rstrip('\n').split('\t')
            if len(t) == 8 and not any(w in t[0] for w in ('Shortcut', 'Test', 'heat', 'HEAT')):
                links.append(tuple(float(v) for v in t[1:4]) + tuple(float(v) for v in t[5:8]))
    flood()
    used = set()
    while True:
        new = [k for k, l in enumerate(links) if k not in used and reached(l[0], l[1], l[2], 6.0)]
        if not new:
            break
        for k in new:
            used.add(k)
            s2 = seed_floor(links[k][3], links[k][4], links[k][5])
            if s2 and s2[0] not in seen:
                seen[s2[0]] = [s2[1]]
                q.append(s2)
        flood()
    print('links %d, used %d' % (len(links), len(used)))
    print('seeds %d, reached %d cells (%.0f s)' % (len(seeds), len(seen), time.time() - t0), flush=True)

    # not places to walk to: cameras, films, effects, sound, fog switches, debug shortcuts and spares, UI poses
    skip = ('Cam', 'IGC', 'VFX', 'Vfx', 'Bank', 'Audio', 'Aud_', 'Fade', 'Map', 'fog', 'Fog', 'rand', 'Shortcut',
            'Spare', 'UI_', 'Test', 'BackupTrig', 'TriggerStart', 'Debug', 'debug', 'Stash', 'Buffer',
            'Xtra', 'mockup', 'cheat', 'Cheat', 'CHEAT', 'backup', 'Backup', 'Temp', 'Invisible', 'Trigger_new')
    sig = []
    for n, i, c, x, y, z in ents:
        if any(s in n for s in skip):
            continue
        if c == 34 or (c == 0 and 'Blinky' in n) or (c == 2800 and not n.startswith('AT_')) or c == 2100:
            if abs(x) > 5000 or abs(y) > 2000 or (x == 0 and y == 0 and z == 0):
                continue
            sig.append((n, c, x, y, z))
    miss = [s for s in sig if not reached(s[2], s[3], s[4], 25.0 if s[1] == 0 else 4.0)]  # markers hang high
    print('significant %d, reachable %d, not reached %d' % (len(sig), len(sig) - len(miss), len(miss)), flush=True)
    for n, c, x, y, z in sorted(miss):
        print('   MISS %-32s class %4d at %8.1f %7.1f %8.1f' % (n, c, x, y, z))


main()
