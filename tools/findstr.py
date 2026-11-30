"""findstr.py SNAP WORD...: offsets of each word in a RAM snapshot as ASCII and UTF-16LE"""
import os, re, sys
D = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "research", "snaps")
data = open(os.path.join(D, sys.argv[1] + ".bin"), "rb").read()
for w in sys.argv[2:]:
    for enc in ("ascii", "utf-16-le"):
        pat = w.encode(enc)
        hits = [m.start() for m in re.finditer(re.escape(pat), data)]
        print("%-20s %-9s %d: %s" % (w, enc, len(hits), " ".join("%08x" % h for h in hits[:20])))
