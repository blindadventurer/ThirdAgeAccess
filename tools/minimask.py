r"""minimask.py: the game's minimaps as walkable masks in world cells, for the mod's planner (access\maps\<level>.mini).

  python -I tools\minimask.py [OUTDIR]       (default mod\maps)
Per level pack and per area minimap movie (tools\minimaps.py: constants l t r b w h, shape polygons): the shape is
placed in the picture by the movie's matrix (the first uniform-scale matrix in 'apti' that is not identity, else
identity; East Moria mausoleum02 0.3455 + (24.55, 11.4)), shape units are 1/16 of a picture pixel, and the picture
spans the world rectangle l..r x t..b (fitted 2026-11-30 on the bot's walked trails: Rohan 24-27d 89 %, Eregion
zone8-9 91 %, Moria mausoleum02 87 % of the upper floor). Light fills (luminance > 0.35) are walkable; dark fills drawn
over them are not. Cells of 0.5 m; walkable grown by 2 cells (1 m) for the fit's error.
File: 'TMIN', u32 version 1, u32 maps; per map float l, t, r, b, u32 cols, rows, then cols*rows bytes (1 walkable).
"""
import os
import struct
import sys

import numpy as np

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DISC = r'C:\Games\TheThirdAge\TLOTR_TTA_Recomp_Bozo\build\disc\DATA\GAME'
PACKS = {'e01c01': '1675_TriggerStart_Eregion_PlayerStart', 'e01c02': '966_Enc01_Watcher_E1C2_Enc02_Balins_E1C2',
         'e01c04': '1043_Enc01_Ambush_E1C4_Enc02_DrumGob_E1C4',
         'e02c01': '916_LightActor_DynamicShadow_LightActor_DynamicShadow1',
         'e02c03': '1421_LightActor_DynamicShadow_LightActor_DynamicShadow1',
         'e02c05': '1041_LightActor_DynamicShadow_Trig_Water', 'e03c01': '1368_TriggerStart_Osgiliath_PlayerStart',
         'e03c02': '1072_LightActor_DynamicShadow_TriggerStart', 'e03c03': '1152_TriggerStart_player_start'}
CELL = 0.5

src = open(os.path.join(ROOT, 'tools', 'minimaps.py'), encoding='utf-8').read().split('def main')[0]
g = {'__file__': os.path.join(ROOT, 'tools', 'minimaps.py'), '__name__': 'minimask'}
exec(src, g)
tt = g['tt']


def light(rgba):
    r, gg, b = bytes.fromhex(rgba)[:3]
    return (0.3 * r + 0.59 * gg + 0.11 * b) / 255 > 0.35


def chunk(p, tag):
    i = p.find(tag)
    return p[i + 8:i + 8 + struct.unpack_from('<I', p, i + 4)[0]] if i >= 0 else b''


def matrix(apti):
    for o in range(0, len(apti) - 24, 4):
        f = struct.unpack_from('<6f', apti, o)
        if f[1] == 0 and f[2] == 0 and 0.01 < f[0] < 20 and abs(f[0] - f[3]) < 1e-4 and f[0] != 1.0 and \
                abs(f[4]) < 2000 and abs(f[5]) < 2000:
            return f[0], f[4], f[5]
    return 1.0, 0.0, 0.0


def bounds(apti):
    """The area shape's declared bounds (Apt shape character: u32 1, 0x09876543, left, top, right, bottom)."""
    k = apti.find(struct.pack('<II', 1, 0x09876543))
    return struct.unpack_from('<4f', apti, k + 8)[2:] if k >= 0 else None


def unit(ibur):
    """Shape units per picture pixel: the first polygon's int16 tag is -2 in maps drawn in 1/16 pixel (Rohan, most
    of Eregion) and +2 in maps drawn in 1/32 (East Moria, Eregion zone3 / zone11); fitted on the trails 2026-11-30."""
    return 32 if len(ibur) > 54 and struct.unpack_from('<h', ibur, 52)[0] > 0 else 16


def mask(c, groups, mat, un=16, size=None):
    l, t, r, b, w, h = (float(c[n]) for n in 'ltrbwh')
    if size:
        w, h = size
    x0, x1, z0, z1 = min(l, r), max(l, r), min(t, b), max(t, b)
    cols, rows = int((x1 - x0) / CELL) + 1, int((z1 - z0) / CELL) + 1
    xs = x0 + (np.arange(cols) + 0.5) * CELL
    zs = z0 + (np.arange(rows) + 0.5) * CELL
    X, Z = np.meshgrid(xs, zs)
    S, TX, TY = mat
    # world -> picture pixel -> shape units
    PX = (((X - l) / (r - l) * w) - TX) / S * un
    PY = (((Z - t) / (b - t) * h) - TY) / S * un
    out = np.zeros((rows, cols), np.uint8)
    for rgba, tris in groups:
        val = 1 if light(rgba) else 0
        for (ax, ay), (bx, by), (cx, cy) in tris:
            den = (by - cy) * (ax - cx) + (cx - bx) * (ay - cy)
            if den == 0:
                continue
            mnx, mxx, mny, mxy = min(ax, bx, cx), max(ax, bx, cx), min(ay, by, cy), max(ay, by, cy)
            sel = (PX >= mnx) & (PX <= mxx) & (PY >= mny) & (PY <= mxy)
            if not sel.any():
                continue
            px, py = PX[sel], PY[sel]
            l1 = ((by - cy) * (px - cx) + (cx - bx) * (py - cy)) / den
            l2 = ((cy - ay) * (px - cx) + (ax - cx) * (py - cy)) / den
            inside = (l1 >= 0) & (l2 >= 0) & (l1 + l2 <= 1)
            idx = np.nonzero(sel)
            out[idx[0][inside], idx[1][inside]] = val
    # grow the walkable 2 cells (1 m)
    grown = out.copy()
    for dj in (-2, -1, 0, 1, 2):
        for di in (-2, -1, 0, 1, 2):
            grown |= np.roll(np.roll(out, dj, 0), di, 1)
    return x0, z0, x1, z1, cols, rows, grown


def main():
    outdir = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'mod', 'maps')
    for pack, key in PACKS.items():
        path = os.path.join(DISC, pack[:4].upper(), pack.upper() + '.SCP')
        data = open(path, 'rb').read()
        maps = []
        trail = []
        # the walked trails of the emulator bot and of the port's test copy (the port reaches every chapter by its
        # states and --warp: Helm's Deep, Osgiliath, Minas Tirith, Pelennor were walked there)
        for f in (os.path.join(ROOT, 'tools', 'pcsx2_dev', 'access', 'maps', key + '.walked.json'),
                  os.path.join('C:/Games/TheThirdAge/TLOTR_TTA_Recomp_Bozo/game_test/access/maps', key + '.walked.json')):
            if os.path.exists(f):
                import json
                trail.append(json.load(open(f))['nodes'])
        for r in tt.scp_resources(data):
            if r['type'].strip() != 'apxf':
                continue
            p = tt.resource_payload(r)
            i = p.find(b'ltit')
            title = p[i + 8:i + 72].split(b'\0')[0].decode('latin-1')
            if not title.startswith(pack + '_'):
                continue
            c = g['constants'](chunk(p, b'snoc'))
            if not all(k in c for k in 'ltrbwh'):
                continue
            ibur = chunk(p, b'ibur')
            groups = g['shapes'](ibur)
            apti = chunk(p, b'itpa')
            # the HUD (port code 0x1e7500 / 0x1e6bc8) sets iAHUD.m.iMap._width / _height to w, h times its zoom, so
            # the picture spans w x h; the shape's own unit (1/16 or 1/32 pixel) and, where they differ from w, h,
            # its declared bounds are the open choices, settled per map on the bot's trail
            un = unit(ibur)
            cands = [('16 w h' + (' matrix' if matrix(apti) != (1.0, 0.0, 0.0) else ''), (16, None, matrix(apti)))]
            if un != 16:
                cands.append(('%d w h' % un, (un, None, (1.0, 0.0, 0.0))))
            bd = bounds(apti)
            if bd and (abs(bd[0] - float(c['w'])) > 2 or abs(bd[1] - float(c['h'])) > 2):
                cands.append(('%d bounds' % un, (un, bd, (1.0, 0.0, 0.0))))
            best = None
            for name, (u_, sz, mt) in cands:
                m = mask(c, groups, mt, u_, sz)
                x0, z0, x1, z1, cols, rows, grid = m
                # the best fit over the trails (the port's Eregion trail has teleported frontier hops off the road)
                f_ = None
                for tr in trail:
                    inside = [(x, z) for x, y, z in tr if x0 <= x < x1 and z0 <= z < z1]
                    if len(inside) >= 30:
                        q = np.mean([grid[int((z - z0) / CELL), int((x - x0) / CELL)] for x, z in inside])
                        f_ = q if f_ is None else max(f_, q)
                if best is None or (f_ is not None and (best[1] is None or f_ > best[1])):
                    best = (name, f_, m)
            model, fit, m = best
            x0, z0, x1, z1, cols, rows, grid = m
            # keep a map only when it fits: the bot's walked places inside it lie on its light fill (60 %+), or,
            # with no trail there, it is at least 10 % light (maps placed by a nested sprite we do not read come out
            # nearly all dark and would wall the whole area off)
            if fit is not None:
                keep = fit >= 0.6
            else:
                keep = False  # not checked against a trail yet: left out until the bot has walked there
            print('   %-30s fit %s light %2.0f%% %-8s (%s)' % (title, '-' if fit is None else '%3.0f%%' % (100 * fit),
                                                     100 * grid.mean(), 'kept' if keep else 'left out', model))
            if keep:
                maps.append((title,) + m)
        blob = bytearray(b'TMIN' + struct.pack('<II', 1, len(maps)))
        for title, x0, z0, x1, z1, cols, rows, m in maps:
            blob += struct.pack('<4f2I', x0, z0, x1, z1, cols, rows) + m.tobytes()
        open(os.path.join(outdir, key + '.mini'), 'wb').write(blob)
        print('%s %-55s %d maps, %s' % (pack, key, len(maps), ', '.join('%s %d%%' % (t[0], 100 * t[7].mean()) for t in maps)))


main()
