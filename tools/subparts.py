"""subparts.py: list the Havok mesh subparts (collision triangles) in a RAM dump, with their bounds in world metres.

  python -I tools\\subparts.py RAM.bin [RAM2.bin ...]
Same match as mod\\src\\collnav.cpp loadTriangles: {vertex base, 12, vertex count, index base, 1, 6, triangle count}.
"""
import struct
import sys

import numpy as np


def subparts(ram):
    w = np.frombuffer(ram, dtype='<u4')
    cand = np.nonzero((w[1:-5] == 12) & ((w[4:-2] & 0xff) == 1) & (w[5:-1] == 6))[0]
    out = []
    for i in cand:
        vb, _, nv, ib, _, _, nt = (int(x) for x in w[i:i + 7])
        if not (0x100000 <= (vb & 0x1ffffff) < 0x2000000 and 0x100000 <= (ib & 0x1ffffff) < 0x2000000):
            continue
        if not (3 <= nv <= 65536 and 1 <= nt <= 200000):
            continue
        vb &= 0x1ffffff
        ib &= 0x1ffffff
        if vb + nv * 12 > len(ram) or ib + nt * 6 > len(ram):
            continue
        v = np.frombuffer(ram, dtype='<f4', count=nv * 3, offset=vb).reshape(-1, 3)
        idx = np.frombuffer(ram, dtype='<u2', count=nt * 3, offset=ib)
        if idx.max() >= nv or not np.isfinite(v).all():
            continue
        out.append((i * 4, vb, nv, ib, nt, v.min(0), v.max(0)))
    return out


for path in sys.argv[1:]:
    ram = open(path, 'rb').read()
    sp = subparts(ram)
    print('%s: %d subparts, %d triangles' % (path, len(sp), sum(s[4] for s in sp)))
    for at, vb, nv, ib, nt, lo, hi in sp:
        print('  %08x vb %08x nv %5d nt %5d  x %8.1f..%8.1f  y %7.1f..%7.1f  z %8.1f..%8.1f' %
              (at, vb, nv, nt, lo[0], hi[0], lo[1], hi[1], lo[2], hi[2]))
