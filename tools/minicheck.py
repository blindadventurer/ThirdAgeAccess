r"""minicheck.py: how many of the bot's walked places fall on the light (walkable) fill of the minimaps covering
them (transform: picture x = (wx - l) / (r - l) * w * 16, picture y = (wz - t) / (b - t) * h * 16; fitted on Rohan's
e02c03_24-27d, 90 %).

  python -I tools\minicheck.py PACK WALKED_JSON
"""
import json
import struct
import sys

src = open(__file__.replace('minicheck.py', 'minimaps.py'), encoding='utf-8').read().split('def main')[0]
g = {'__file__': __file__, '__name__': 'minicheck'}
exec(src, g)


def light(rgba):
    r, gg, b = bytes.fromhex(rgba)[:3]
    return (0.3 * r + 0.59 * gg + 0.11 * b) / 255 > 0.35


def main():
    data = open(sys.argv[1], 'rb').read()
    nodes = json.load(open(sys.argv[2]))['nodes']
    base = sys.argv[1].replace('\\', '/').split('/')[-1].split('.')[0].lower()
    tt = g['tt']
    for r in tt.scp_resources(data):
        if r['type'].strip() != 'apxf':
            continue
        p = tt.resource_payload(r)
        i = p.find(b'ltit')
        title = p[i + 8:i + 72].split(b'\0')[0].decode('latin-1')
        if not title.startswith(base + '_'):
            continue
        k = p.find(b'snoc')
        c = g['constants'](p[k + 8:k + 8 + struct.unpack_from('<I', p, k + 4)[0]])
        j = p.find(b'ibur')
        groups = g['shapes'](p[j + 8:j + 8 + struct.unpack_from('<I', p, j + 4)[0]])
        l, t, rr, b, w, h = (c.get(n) for n in 'ltrbwh')
        pts = [(x, z) for x, y, z in nodes if min(l, rr) <= x <= max(l, rr) and min(t, b) <= z <= max(t, b)]
        if not pts:
            print(title, 'no walked places inside')
            continue

        def walk(px, py):
            state = False
            for rgba, tris in groups:
                for (ax, ay), (bx, by), (cx, cy) in tris:
                    den = (by - cy) * (ax - cx) + (cx - bx) * (ay - cy)
                    if den == 0:
                        continue
                    l1 = ((by - cy) * (px - cx) + (cx - bx) * (py - cy)) / den
                    l2 = ((cy - ay) * (px - cx) + (ax - cx) * (py - cy)) / den
                    if l1 >= 0 and l2 >= 0 and l1 + l2 <= 1:
                        state = light(rgba)
            return state
        step = max(1, len(pts) // 120)
        sample = pts[::step]
        res = []
        for swap in (False, True):
            for fx in (False, True):
                for fz in (False, True):
                    hit = 0
                    for x, z in sample:
                        u, v = (x - l) / (rr - l), (z - t) / (b - t)
                        if fx:
                            u = 1 - u
                        if fz:
                            v = 1 - v
                        if swap:
                            u, v = v, u
                        hit += walk(u * w * 16, v * h * 16)
                    res.append((hit / len(sample), swap, fx, fz))
        res.sort(reverse=True)
        print('%-24s n %-6s a %-5s %4d places: best %3.0f %% %s, plain %3.0f %%' % (
            title, c.get('n'), c.get('a'), len(sample), 100 * res[0][0], res[0][1:],
            100 * [q for q in res if q[1:] == (False, False, False)][0][0]))


main()
