r"""minibbox.py: test the HUD's own minimap placement (port code 0x1e7500 / 0x1e6bc8, read 2026-11-30): the hero sits at
w' * (x - l) / (r - l), h' * (z - t) / (b - t) inside the map clip, where w', h' are the picture size times the zoom,
and the clip is stretched Flash-style (_width / _height) so its content's bounding box spans w' x h'. So in shape units:
X = X0 + u * (xmax - xmin), Y = Y0 + v * (ymax - ymin), with X0 either 0 (registration point) or xmin.
Compares with the old model (u * w * 16) on the bot's walked trails, per area movie.

  python -I tools\minibbox.py            (all packs with a walked trail)
"""
import json
import os
import struct

import numpy as np

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DISC = r'C:\Games\TheThirdAge\TLOTR_TTA_Recomp_Bozo\build\disc\DATA\GAME'
_ms = open(os.path.join(ROOT, 'tools', 'minimask.py'), encoding='utf-8').read()
PACKS = eval(_ms[_ms.index('PACKS = ') + 8:_ms.index('CELL = ')])
g = {'__file__': os.path.join(ROOT, 'tools', 'minimaps.py'), '__name__': 'minibbox'}
exec(open(os.path.join(ROOT, 'tools', 'minimaps.py'), encoding='utf-8').read().split('def main')[0], g)
tt = g['tt']


def light(rgba):
    r, gg, b = bytes.fromhex(rgba)[:3]
    return (0.3 * r + 0.59 * gg + 0.11 * b) / 255 > 0.35


def raster(groups, sc):
    allv = np.array([v for _, ts in groups for tri in ts for v in tri], float)
    x0, y0 = allv.min(0)
    x1, y1 = allv.max(0)
    W, H = int((x1 - x0) * sc) + 2, int((y1 - y0) * sc) + 2
    img = np.zeros((H, W), np.uint8)
    for rgba, tris in groups:
        val = 1 if light(rgba) else 0
        for tri in tris:
            xs = (np.array([q[0] for q in tri]) - x0) * sc
            ys = (np.array([q[1] for q in tri]) - y0) * sc
            a0, a1 = int(max(0, xs.min())), int(min(W - 1, xs.max() + 1))
            b0, b1 = int(max(0, ys.min())), int(min(H - 1, ys.max() + 1))
            if a1 < a0 or b1 < b0:
                continue
            X, Y = np.meshgrid(np.arange(a0, a1 + 1) + 0.5, np.arange(b0, b1 + 1) + 0.5)
            (p1, p2), (q1, q2), (r1, r2) = zip(xs, ys)
            den = (q2 - r2) * (p1 - r1) + (r1 - q1) * (p2 - r2)
            if den == 0:
                continue
            L1 = ((q2 - r2) * (X - r1) + (r1 - q1) * (Y - r2)) / den
            L2 = ((r2 - p2) * (X - r1) + (p1 - r1) * (Y - r2)) / den
            m = (L1 >= 0) & (L2 >= 0) & (L1 + L2 <= 1)
            img[b0:b1 + 1, a0:a1 + 1][m] = val
    return img, (x0, y0, x1, y1)


def main():
    for pack, key in PACKS.items():
        wp = os.path.join(ROOT, 'tools', 'pcsx2_dev', 'access', 'maps', key + '.walked.json')
        if not os.path.exists(wp):
            continue
        nodes = np.array([(x, z) for x, y, z in json.load(open(wp))['nodes']], float)
        data = open(os.path.join(DISC, pack[:4].upper(), pack.upper() + '.SCP'), 'rb').read()
        for r in tt.scp_resources(data):
            if r['type'].strip() != 'apxf':
                continue
            p = tt.resource_payload(r)
            i = p.find(b'ltit')
            title = p[i + 8:i + 72].split(b'\0')[0].decode('latin-1')
            if not title.startswith(pack + '_'):
                continue
            k = p.find(b'snoc')
            c = g['constants'](p[k + 8:k + 8 + struct.unpack_from('<I', p, k + 4)[0]])
            j = p.find(b'ibur')
            if j < 0 or not all(n in c for n in 'ltrbwh'):
                continue
            groups = g['shapes'](p[j + 8:j + 8 + struct.unpack_from('<I', p, j + 4)[0]])
            if not groups:
                continue
            l, t, rr, b, w, h = (float(c[n]) for n in 'ltrbwh')
            m = (nodes[:, 0] >= min(l, rr)) & (nodes[:, 0] <= max(l, rr)) & (nodes[:, 1] >= min(t, b)) & (nodes[:, 1] <= max(t, b))
            pts = nodes[m]
            if len(pts) < 20:
                continue
            if len(pts) > 400:
                pts = pts[np.linspace(0, len(pts) - 1, 400).astype(int)]
            sc = 1 / 16.0
            img, (x0, y0, x1, y1) = raster(groups, sc)
            U = (pts[:, 0] - l) / (rr - l)
            V = (pts[:, 1] - t) / (b - t)

            def score(X, Y):
                px = ((X - x0) * sc).astype(int)
                py = ((Y - y0) * sc).astype(int)
                ok = (px >= 0) & (px < img.shape[1]) & (py >= 0) & (py < img.shape[0])
                return 100.0 * img[py[ok], px[ok]].sum() / len(X)
            res = []
            a = p.find(b'itpa')
            ap = p[a + 8:a + 8 + struct.unpack_from('<I', p, a + 4)[0]]
            kk = ap.find(struct.pack('<II', 1, 0x09876543))
            bw, bh = (struct.unpack_from('<4f', ap, kk + 8)[2:] if kk >= 0 else (w, h))
            for unit in (16, 32):
                for fx in (0, 1):
                    for fz in (0, 1):
                        u = 1 - U if fx else U
                        v = 1 - V if fz else V
                        res.append((score(u * bw * unit, v * bh * unit), unit, fx, fz))
            res.sort(reverse=True)
            sign = struct.unpack_from('<h', p, j + 8 + 52)[0]
            pick = 32 if sign > 0 else 16
            sc0 = max(q[0] for q in res if q[1] == pick)
            fl = [q[2:] for q in res if q[1] == pick][0]
            print('%-26s B %4.0f %4.0f w %4.0f %4.0f n %s a %s sign %2d -> unit %d: %3.0f flip %s | pts %4d  plain16 %3.0f  best %3.0f unit %d flip %d %d   ext/w16 %.2f %.2f' % (
                title, bw, bh, w, h, c.get('n'), c.get('a'), sign, pick, sc0, fl, len(pts), [q for q in res if q[1:] == (16, 0, 0)][0][0], res[0][0], res[0][1], res[0][2], res[0][3],
                (x1 - x0) / (w * 16), (y1 - y0) / (h * 16)), flush=True)


main()
