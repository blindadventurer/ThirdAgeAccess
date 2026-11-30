"""Find RAM cells that follow a cursor: ndiff.py STEP name=idx name=idx ...

Each snapshot (research/snaps/NAME.bin) is labelled with the menu index shown at the
time. A cell is a hit when snapshots with the same index hold the same value and
the value moves by a constant step per index (v = base + k * idx, k != 0).
STEP is the cell size in bytes (1, 2 or 4).
"""
import os
import sys

import numpy as np

D = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "research", "snaps")
size = int(sys.argv[1])
pairs = [a.split("=") for a in sys.argv[2:]]
dt = {1: np.uint8, 2: np.uint16, 4: np.uint32}[size]
snaps = [(np.fromfile(os.path.join(D, n + ".bin"), dtype=dt).astype(np.int64), int(v)) for n, v in pairs]
idx = sorted({v for _, v in snaps})
first = {}
ok = np.ones(len(snaps[0][0]), dtype=bool)
for a, v in snaps:
    if v in first:
        ok &= a == first[v]
    else:
        first[v] = a
i0, i1 = idx[0], idx[1]
k = (first[i1] - first[i0])
ok &= k != 0
for v in idx[2:]:
    ok &= (first[v] - first[i0]) * (i1 - i0) == k * (v - i0)
hits = np.nonzero(ok)[0]
print(len(hits), "hits")
for i in hits[:80]:
    print("%08x  %s" % (i * size, " ".join("%d=%x" % (v, first[v][i]) for v in idx)))
