"""itemdump.py SNAP P [N]: entries of the menu object P: base, array, count, item class, then
the first N entries as words with the strings they point to and inline text."""
import sys, numpy as np
raw = open("../research/snaps/%s.bin" % sys.argv[1], "rb").read()[:0x2000000]; u = np.frombuffer(raw, "<u4")
P = int(sys.argv[2], 16); N = int(sys.argv[3]) if len(sys.argv) > 3 else 3
base = int(u[P // 4]); ao, io = (0x24, 0x30) if base == 0x003810D8 else (0x8C, 0x98)
arr, cnt, cls = int(u[(P + ao) // 4]), int(u[(P + ao + 4) // 4]), int(u[(P + io) // 4])
print("P %08x base %08x arr %08x count %d item class %08x index %d" % (P, base, arr, cnt, cls, u[(P + 0x18) // 4]))
def s(p):
    if not 0x100000 <= p < 0x2000000: return ""
    b = raw[p:p + 60].split(b"\0")[0]
    return repr(b.decode("utf-8", "replace")) if len(b) >= 2 and all(c >= 32 for c in b) else ""
for o in range(0, 0x30 * N, 4):
    w = int(u[(arr + o) // 4]); b = raw[arr + o:arr + o + 4]
    print("+%03x %08x %-6r %s" % (o, w, b, s(w)))
