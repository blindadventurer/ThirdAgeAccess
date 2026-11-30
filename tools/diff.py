"""Find RAM values that follow a sequence: diff.py STEP name=value name=value ... (STEP 1/2/4 bytes)"""
import os, sys, struct
D = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "research", "snaps")
size = int(sys.argv[1]); pairs = [a.split("=") for a in sys.argv[2:]]
fmt = {1: "B", 2: "H", 4: "I"}[size]
import array
arrs = []
for n, v in pairs:
    a = array.array(fmt); a.frombytes(open(os.path.join(D, n + ".bin"), "rb").read()); arrs.append((a, int(v, 0)))
first = arrs[0][0]
hits = [i for i in range(len(first)) if all(a[i] == v for a, v in arrs)]
print(len(hits), "hits")
for i in hits[:60]:
    print("%08x" % (i * size))
