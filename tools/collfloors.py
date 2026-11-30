"""collfloors.py: floor heights in a level's .coll file (TCOL, collnav.cpp's loader) under points.
  python -I tools\collfloors.py LEVEL.coll X Z [X Z ...]
Prints every triangle with |ny| >= 0.3 over each (x, z), with its block index and height.
"""
import struct
import sys

import numpy as np

b = open(sys.argv[1], 'rb').read()
assert b[:4] == b'TCOL'
nblk = struct.unpack_from('<I', b, 8)[0]
o = 12
blocks = []
for k in range(nblk):
    nv, nt = struct.unpack_from('<II', b, o)
    o += 8
    v = np.frombuffer(b, '<f4', nv * 3, o).reshape(-1, 3)
    o += nv * 12
    ix = np.frombuffer(b, '<u2', nt * 3, o).reshape(-1, 3)
    o += nt * 6 + (2 if (nt * 6) % 4 else 0)
    blocks.append((v, ix))
pts = list(map(float, sys.argv[2:]))
for x, z in zip(pts[0::2], pts[1::2]):
    hits = []
    for bi, (v, ix) in enumerate(blocks):
        a, c, d = v[ix[:, 0]], v[ix[:, 1]], v[ix[:, 2]]
        n = np.cross(c - a, d - a)
        ln = np.linalg.norm(n, axis=1) + 1e-9
        ny = np.abs(n[:, 1]) / ln
        # barycentric in xz
        def s(p1, p2, px, pz):
            return (px - p2[:, 0]) * (p1[:, 2] - p2[:, 2]) - (p1[:, 0] - p2[:, 0]) * (pz - p2[:, 2])
        d1, d2, d3 = s(a, c, x, z), s(c, d, x, z), s(d, a, x, z)
        inside = ~(((d1 < 0) | (d2 < 0) | (d3 < 0)) & ((d1 > 0) | (d2 > 0) | (d3 > 0)))
        for t in np.nonzero(inside & (ny >= 0.3))[0]:
            nn = n[t]
            y = a[t, 1] - (nn[0] * (x - a[t, 0]) + nn[2] * (z - a[t, 2])) / nn[1]
            hits.append((round(float(y), 2), bi))
    print('%.1f %.1f:' % (x, z), sorted(set(hits)))
