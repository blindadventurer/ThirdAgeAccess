"""handles.py SNAP HX HY HZ: placed-object handles (signature +0x24 = 0x00020AF0) with name id,
name from the level's Cnam table, placement position from the blob (+0x1C -> blob, position at blob+0x70)."""
import sys, numpy as np, re
raw = open("../research/snaps/%s.bin" % sys.argv[1], "rb").read()[:0x2000000]
u = np.frombuffer(raw, "<u4"); f = np.frombuffer(raw, "<f4")
hx, hy, hz = map(float, sys.argv[2:5])
# Cnam table: tag 'Cnam' (bytes 'manC'), size, ?, count, then entries id + name[28]
names = {}
for m in re.finditer(b"manC", raw):
    p = m.start()
    cnt = int.from_bytes(raw[p + 12:p + 16], "little")
    if not 0 < cnt < 10000: continue
    for k in range(cnt):
        e = p + 16 + k * 0x20
        names[int.from_bytes(raw[e:e + 4], "little")] = raw[e + 4:e + 0x20].split(b"\0")[0].decode("ascii", "replace")
    print("Cnam at %08x count %d" % (p, cnt))
idx = np.nonzero(u == 0x00020AF0)[0] - 9
rows = []
for q in idx:
    nid, blob = int(u[q + 1]), int(u[q + 7])
    if not (0x100000 <= blob < 0x2000000) or blob % 4: continue
    b = blob // 4
    x, y, z = f[b + 28], f[b + 29], f[b + 30]
    d = ((x - hx) ** 2 + (y - hy) ** 2 + (z - hz) ** 2) ** .5 if np.isfinite([x, y, z]).all() else 1e9
    rows.append((d, "%08x id=%04x rec=%08x blob=%08x w=%.1f pos %8.1f %7.1f %8.1f d=%6.1f %s" % (q * 4, nid, u[q + 3], blob, f[b + 31], x, y, z, d, names.get(nid, "?"))))
rows.sort()
print(len(rows), "handles")
for d, s in rows: print(s)
