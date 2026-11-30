"""hexd.py SNAP ADDR LEN: hex dump of a snapshot region"""
import os, sys
D = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "research", "snaps")
data = open(os.path.join(D, sys.argv[1] + ".bin"), "rb").read()
a = int(sys.argv[2], 16) & ~15; n = int(sys.argv[3], 0)
for o in range(a, a + n, 16):
    b = data[o:o + 16]
    print("%08x  %s  %s" % (o, " ".join("%08x" % int.from_bytes(b[i:i+4], "little") for i in range(0, 16, 4)),
                            "".join(chr(c) if 32 <= c < 127 else "." for c in b)))
