"""cdiff.py STEP name=idx ...: cells constant within each index class and different between classes."""
import os, sys
import numpy as np
D = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "research", "snaps")
size = int(sys.argv[1]); pairs = [a.split("=") for a in sys.argv[2:]]
dt = {1: np.uint8, 2: np.uint16, 4: np.uint32}[size]
first = {}; ok = None
for n, v in pairs:
    a = np.fromfile(os.path.join(D, n + ".bin"), dtype=dt)
    if ok is None: ok = np.ones(len(a), bool)
    if v in first: ok &= a == first[v]
    else: first[v] = a
ks = sorted(first)
for i in range(len(ks)):
    for j in range(i + 1, len(ks)):
        ok &= first[ks[i]] != first[ks[j]]
h = np.nonzero(ok)[0]
print(len(h), "hits")
for i in h[:int(os.environ.get("N", 60))]:
    print("%08x  %s" % (i * size, " ".join("%s=%x" % (k, first[k][i]) for k in ks)))
