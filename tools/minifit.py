r"""minifit.py: fit a minimap's placement (shape units per picture: scale and offset per axis) on the bot's walked
trail, for maps where shape extent and picture size disagree (Eregion zone11: shapes 994 px wide, picture 301).

  python -I tools\minifit.py PACK MOVIE WALKED_JSON
Model: shape X = X0 + (wx - l) / (r - l) * SX, shape Y = Y0 + (wz - t) / (b - t) * SY; tries SX, SY between 0.4 and
4 times w*16 / h*16 and X0, Y0 over the shape's range; prints the best fits and the ratio to w*16, h*16 and to the
shape's bounding box.
"""
import json
import struct
import sys

import numpy as np

src = open(__file__.replace('minifit.py', 'minimaps.py'), encoding='utf-8').read().split('def main')[0]
g = {'__file__': __file__, '__name__': 'minifit'}
exec(src, g)
tt = g['tt']


def light(rgba):
    r, gg, b = bytes.fromhex(rgba)[:3]
    return (0.3 * r + 0.59 * gg + 0.11 * b) / 255 > 0.35


def main():
    data = open(sys.argv[1], 'rb').read()
    nodes = json.load(open(sys.argv[3]))['nodes']
    for r in tt.scp_resources(data):
        if r['type'].strip() != 'apxf':
            continue
        p = tt.resource_payload(r)
        if (sys.argv[2] + '\0').encode() not in p[:80]:
            continue
        k = p.find(b'snoc')
        c = g['constants'](p[k + 8:k + 8 + struct.unpack_from('<I', p, k + 4)[0]])
        j = p.find(b'ibur')
        groups = g['shapes'](p[j + 8:j + 8 + struct.unpack_from('<I', p, j + 4)[0]])
        l, t, rr, b, w, h = (float(c[n]) for n in 'ltrbwh')
        allv = np.array([v for _, ts in groups for tri in ts for v in tri], float)
        bx0, by0 = allv.min(0)
        bx1, by1 = allv.max(0)
        pts = np.array([(x, z) for x, y, z in nodes if min(l, rr) <= x <= max(l, rr) and min(t, b) <= z <= max(t, b)])
        if len(pts) > 160:
            pts = pts[np.linspace(0, len(pts) - 1, 160).astype(int)]
        U = (pts[:, 0] - l) / (rr - l)
        V = (pts[:, 1] - t) / (b - t)
        # raster the walkable shape once at 1/32 resolution for fast lookups
        sc = 1 / 32.0
        W, H = int(bx1 * sc) + 2, int(by1 * sc) + 2
        img = np.zeros((H, W), np.uint8)
        for rgba, tris in groups:
            val = 1 if light(rgba) else 0
            for (ax, ay), (cx_, cy_), (dx, dy) in tris:
                xs, ys = np.array([ax, cx_, dx]) * sc, np.array([ay, cy_, dy]) * sc
                x0, x1 = int(max(0, xs.min())), int(min(W - 1, xs.max() + 1))
                y0, y1 = int(max(0, ys.min())), int(min(H - 1, ys.max() + 1))
                if x1 < x0 or y1 < y0:
                    continue
                X, Y = np.meshgrid(np.arange(x0, x1 + 1) + 0.5, np.arange(y0, y1 + 1) + 0.5)
                (a1, a2), (b1, b2), (c1, c2) = zip(xs, ys)
                den = (b2 - c2) * (a1 - c1) + (c1 - b1) * (a2 - c2)
                if den == 0:
                    continue
                L1 = ((b2 - c2) * (X - c1) + (c1 - b1) * (Y - c2)) / den
                L2 = ((c2 - a2) * (X - c1) + (a1 - c1) * (Y - c2)) / den
                m = (L1 >= 0) & (L2 >= 0) & (L1 + L2 <= 1)
                img[y0:y1 + 1, x0:x1 + 1][m] = val
        best = []
        for fx in (False, True):
            for fz in (False, True):
                u = 1 - U if fx else U
                v = 1 - V if fz else V
                for ksx in np.linspace(0.4, 4.0, 37):
                    SX = ksx * w * 16
                    for ksy in np.linspace(0.4, 4.0, 37):
                        SY = ksy * h * 16
                        for X0 in np.linspace(bx0 - 0.3 * SX, bx1 - 0.7 * SX, 12):
                            for Y0 in np.linspace(by0 - 0.3 * SY, by1 - 0.7 * SY, 12):
                                px = ((X0 + u * SX) * sc).astype(int)
                                py = ((Y0 + v * SY) * sc).astype(int)
                                ok = (px >= 0) & (px < W) & (py >= 0) & (py < H)
                                hit = img[py[ok], px[ok]].sum() / len(u)
                                best.append((hit, fx, fz, ksx, ksy, X0, Y0))
        best.sort(key=lambda q: -q[0])
        print(sys.argv[2], 'w', w, 'h', h, 'bbox', (bx0, bx1, by0, by1), len(pts), 'places')
        for q in best[:5]:
            hit, fx, fz, ksx, ksy, X0, Y0 = q
            print('  %3.0f %%  flip %s %s  SX %.2f*w16 (%.2f of bbox)  SY %.2f*h16 (%.2f of bbox)  X0 %.0f Y0 %.0f' % (
                100 * hit, fx, fz, ksx, ksx * w * 16 / (bx1 - bx0), ksy, ksy * h * 16 / (by1 - by0), X0, Y0))


main()
