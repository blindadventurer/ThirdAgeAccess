"""ptrs.py SNAP LO HI: words in the snapshot whose value lies in [LO, HI)"""
import sys, numpy as np
d = np.frombuffer(open("../research/snaps/%s.bin" % sys.argv[1], "rb").read(), "<u4")
lo, hi = int(sys.argv[2], 16), int(sys.argv[3], 16)
idx = np.nonzero((d >= lo) & (d < hi))[0]
print(len(idx))
for i in idx[:80]:
    print("%08x -> %08x" % (i * 4, d[i]))
