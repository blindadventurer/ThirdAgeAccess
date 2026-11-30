"""matscan.py SNAP X Y Z [R]: 4x4 float matrices (rotation rows unit length, w column 0,0,0,1)
whose translation lies within R of (X,Y,Z); prints address, position, distance, the word 0x10 before."""
import sys, numpy as np
raw = open("../research/snaps/%s.bin" % sys.argv[1], "rb").read()[:0x2000000]
f = np.frombuffer(raw, "<f4"); u = np.frombuffer(raw, "<u4")
X, Y, Z = map(float, sys.argv[2:5]); R = float(sys.argv[5]) if len(sys.argv) > 5 else 100
n = len(f)
i = np.arange(0, n - 16, 4)          # 16-byte aligned
with np.errstate(all="ignore"):
    w = (f[i + 15] == 1.0) & (f[i + 3] == 0) & (f[i + 7] == 0) & (f[i + 11] == 0)
    i = i[w]
    for r in (0, 4, 8):
        l = f[i + r] ** 2 + f[i + r + 1] ** 2 + f[i + r + 2] ** 2
        i = i[np.abs(l[...] - 1) < 0.02] if True else i
    d = np.sqrt((f[i + 12] - X) ** 2 + (f[i + 13] - Y) ** 2 + (f[i + 14] - Z) ** 2)
    k = d < R
    i, d = i[k], d[k]
o = np.argsort(d)
print(len(i), "matrices")
for j in o[:300]:
    a = i[j]
    print("%08x pos %8.2f %8.2f %8.2f  d=%6.1f  prev=%08x %08x  next=%08x %08x" % (a * 4, f[a + 12], f[a + 13], f[a + 14], d[j], u[a - 4], u[a - 3], u[a + 16], u[a + 17]))
