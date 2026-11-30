r"""minimaps.py: the game's minimap pictures (per area Apt movies "<pack>_<zones>d" in the level pack) as vector
triangles, with their placement in the world.

  python -I tools\minimaps.py PACK [--png OUTDIR]
An area movie ('apxf', title e.g. e02c03_70-75d): 'cons' (Apt constant file) holds the variables the HUD reads
(Ghidra 0x1e6640: iAHUD.mh.l / t / r / b world bounds, w / h picture size, a, n); 'rubi' holds filled shapes:
groups {.., colour RGBA, ..} then triangles, each the marker -3 (0xfffd) and three (x, y) int16 vertices.
Prints each movie's constants, colours and triangle counts; --png draws each picture (all groups, own colours).
"""
import importlib.util
import os
import struct
import sys
import zlib

spec = importlib.util.spec_from_file_location(
    'tt', r'C:\Games\TheThirdAge\TLOTR_TTA_Recomp_Bozo\source\tools\tta_textures.py')
tt = importlib.util.module_from_spec(spec)
spec.loader.exec_module(tt)


def chunks(p):
    o, out = 8, {}
    while o + 8 <= len(p):
        tag = p[o:o + 4][::-1].decode('latin-1')
        sz = struct.unpack_from('<I', p, o + 4)[0]
        if sz <= 0 or o + 8 + sz > len(p):
            break
        out.setdefault(tag, p[o + 8:o + 8 + sz])
        o = (o + 8 + sz + 3) & ~3
    return out


def constants(cons):
    """name -> value from the Apt constant file: entries of 8 bytes from +0x20, {1, name offset} followed by
    {7, int} or {6, float bits} (e02c03_24-27d: l 400, t -250, r 650, b 50, w 750, h 900, n 270, a -90)."""
    out = {}
    o = 0x20
    while o + 16 <= len(cons):
        t, v = struct.unpack_from('<Ii', cons, o)
        t2, v2 = struct.unpack_from('<Ii', cons, o + 8)
        if t == 1 and t2 in (6, 7) and 0 <= v < len(cons):
            name = cons[v:].split(b'\0')[0].decode('latin-1')
            out[name] = v2 if t2 == 7 else struct.unpack('<f', struct.pack('<i', v2))[0]
            o += 16
            continue
        o += 8
    return out


def shapes(rubi):
    """[(rgba, [triangles])]: each colour group is {u32 2, RGBA with alpha 0x7f, 32 zero bytes} and then polygons, one
    after another: int16 vertex count k (negative in Rohan's maps, positive in Moria's: |k| counts) and k (x, y)
    int16 vertices, fanned into triangles; the group ends at the first value that cannot be a count."""
    groups = []
    n = len(rubi)
    o = 0
    while o + 8 <= n:
        if struct.unpack_from('<I', rubi, o)[0] == 2 and rubi[o + 7] == 0x7f and o + 40 <= n and                 rubi[o + 8:o + 40] == bytes(32):
            cur = (rubi[o + 4:o + 8].hex(), [])
            groups.append(cur)
            q = o + 40
            while q + 2 <= n:
                k = abs(struct.unpack_from('<h', rubi, q)[0])
                if not 3 <= k <= 64 or q + 2 + 4 * k > n:
                    break
                v = struct.unpack_from('<%dh' % (2 * k), rubi, q + 2)
                pts = [(v[2 * j], v[2 * j + 1]) for j in range(k)]
                for j in range(1, k - 1):
                    cur[1].append((pts[0], pts[j], pts[j + 1]))
                q += 2 + 4 * k
            o = q
            continue
        o += 4
    return groups


def png(path, w, h, rgb):
    raw = b''.join(b'\0' + bytes(rgb[y * w * 3:(y + 1) * w * 3]) for y in range(h))

    def ch(t, x):
        return struct.pack('>I', len(x)) + t + x + struct.pack('>I', zlib.crc32(t + x) & 0xffffffff)
    open(path, 'wb').write(b'\x89PNG\r\n\x1a\n' + ch(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0)) +
                           ch(b'IDAT', zlib.compress(raw)) + ch(b'IEND', b''))


def raster(groups, w, h, scale):
    img = bytearray(w * h * 3)
    for rgba, tris in groups:
        col = bytes.fromhex(rgba)[:3]
        for (a, b, c) in tris:
            xs = [p[0] * scale for p in (a, b, c)]
            ys = [p[1] * scale for p in (a, b, c)]
            x0, x1 = max(0, int(min(xs))), min(w - 1, int(max(xs)) + 1)
            y0, y1 = max(0, int(min(ys))), min(h - 1, int(max(ys)) + 1)
            (ax, ay), (bx, by), (cx, cy) = zip(xs, ys)
            den = (by - cy) * (ax - cx) + (cx - bx) * (ay - cy)
            if abs(den) < 1e-9:
                continue
            for y in range(y0, y1 + 1):
                for x in range(x0, x1 + 1):
                    l1 = ((by - cy) * (x - cx) + (cx - bx) * (y - cy)) / den
                    l2 = ((cy - ay) * (x - cx) + (ax - cx) * (y - cy)) / den
                    if l1 >= -0.01 and l2 >= -0.01 and l1 + l2 <= 1.01:
                        q = (y * w + x) * 3
                        img[q:q + 3] = col
    return img


def main():
    pack = sys.argv[1]
    data = open(pack, 'rb').read()
    outdir = sys.argv[sys.argv.index('--png') + 1] if '--png' in sys.argv else None
    base = os.path.splitext(os.path.basename(pack))[0].lower()
    for r in tt.scp_resources(data):
        if r['type'].strip() != 'apxf':
            continue
        p = tt.resource_payload(r)
        ch = chunks(p)
        title = ch.get('titl', b'').split(b'\0')[0].decode('latin-1')
        if not title.startswith(base + '_'):
            continue
        k = p.find(b'snoc')  # the constant file, found by its tag (an odd-sized 'alig' chunk breaks the walk)
        cons = constants(p[k + 8:k + 8 + struct.unpack_from('<I', p, k + 4)[0]] if k >= 0 else b'')
        i = p.find(b'ibur')  # the geometry chunk ('rubi' stored reversed), found by its tag
        rubi = p[i + 8:i + 8 + struct.unpack_from('<I', p, i + 4)[0]] if i >= 0 else b''
        groups = shapes(rubi)
        allv = [v for _, t in groups for tri in t for v in tri]
        rng = (min(v[0] for v in allv), max(v[0] for v in allv), min(v[1] for v in allv), max(v[1] for v in allv)) if allv else ()
        print(title, cons, [(g[0], len(g[1])) for g in groups], 'vertex range', rng)
        if outdir and allv:
            os.makedirs(outdir, exist_ok=True)
            scale = 0.1
            w = int(rng[1] * scale) + 2
            h = int(rng[3] * scale) + 2
            png(os.path.join(outdir, title + '.png'), w, h, raster(groups, w, h, scale))


main()
