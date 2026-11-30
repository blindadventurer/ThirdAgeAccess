"""ents.py SNAP HX HY HZ: runtime entities: E+0x10 runtime index, E+0x14 name id (in the Cnam table),
E+0x18 type, E+0x1C = -1; position (x, y, z, 1.0) at E-0x30."""
import sys, re, numpy as np
from collections import Counter
raw = open("../research/snaps/%s.bin" % sys.argv[1], "rb").read()[:0x2000000]
u = np.frombuffer(raw, "<u4"); f = np.frombuffer(raw, "<f4")
hx, hy, hz = map(float, sys.argv[2:5])
names = {}
for m in re.finditer(b"manC", raw):
    p = m.start(); cnt = int.from_bytes(raw[p + 12:p + 16], "little")
    if not 100 < cnt < 10000: continue
    for k in range(cnt):
        e = p + 16 + k * 0x20
        names[int.from_bytes(raw[e:e + 4], "little")] = raw[e + 4:e + 0x20].split(b"\0")[0].decode("ascii", "replace")
ids = np.array(sorted(names), dtype=np.uint32)
cand = np.nonzero((u[7:] == 0xFFFFFFFF))[0]          # q+7 == -1  -> q = cand
q = cand
q = q[np.isin(u[q + 5], ids) & (u[q + 6] < 0x100) & (u[q + 4] < 0x1000) & (q > 12)]
rows = []; types = Counter()
for e in q:
    x, y, z, w = f[e - 12], f[e - 11], f[e - 10], f[e - 9]
    if w != 1.0: continue
    d = ((x - hx) ** 2 + (y - hy) ** 2 + (z - hz) ** 2) ** .5
    t = int(u[e + 6]); types[t] += 1
    rows.append((d, "%08x idx=%03x type=%02x id=%04x pos %8.1f %7.1f %8.1f d=%6.1f  %s" % (e * 4, u[e + 4], t, u[e + 5], x, y, z, d, names[int(u[e + 5])])))
rows.sort()
print(len(rows), "entities; types:", sorted(types.items()))
for d, s in rows: print(s)
