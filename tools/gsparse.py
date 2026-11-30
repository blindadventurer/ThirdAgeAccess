"""gsparse.py DUMP: parse a PCSX2 .gs frame dump (uncompressed), decode GIF packets and print
the primitives drawn in a screen rectangle (default: the radar, top right)."""
import struct, sys
d = open(sys.argv[1], "rb").read()
o = 0
crc = struct.unpack_from("<I", d, o)[0]; o += 4
if crc == 0xFFFFFFFF:
    hsz = struct.unpack_from("<I", d, o)[0]; o += 4
    hdr = struct.unpack_from("<9I", d, o)
    o += hsz
    o += hdr[1]                            # state data, size from the header
else:
    ssz = struct.unpack_from("<I", d, o)[0]; o += 4 + ssz
o += 8192                                  # registers
packets = []
while o < len(d):
    pid = d[o]; o += 1
    if pid == 0:
        path = d[o]; size = struct.unpack_from("<I", d, o + 1)[0]; o += 5
        packets.append((path, d[o:o + size])); o += size
    elif pid == 1:
        o += 1
    elif pid == 2:
        o += 4
    elif pid == 3:
        o += 8192
    else:
        print("unknown packet", pid, "at", o); break
print("transfers", len(packets), "paths", sorted(set(p for p, _ in packets)))

prims = []   # (prim, tme, list of (x, y, rgba, uv))
def gif(data):
    q = 0
    st = {"prim": 0, "rgba": 0, "verts": [], "uv": None, "fbp": None}
    while q + 16 <= len(data):
        lo, hi = struct.unpack_from("<QQ", data, q); q += 16
        nloop = lo & 0x7FFF; pre = (lo >> 46) & 1; prim = (lo >> 47) & 0x7FF; flg = (lo >> 58) & 3; nreg = (lo >> 60) & 0xF or 16
        if pre:
            st["prim"] = prim; st["verts"] = []
        regs = [(hi >> (4 * i)) & 0xF for i in range(nreg)]
        if flg == 0:          # PACKED
            for _ in range(nloop):
                for r in regs:
                    a, b = struct.unpack_from("<QQ", data, q); q += 16
                    if r == 0x1:    # RGBAQ
                        st["rgba"] = (a & 0xFF, (a >> 32) & 0xFF, b & 0xFF, (b >> 32) & 0xFF)
                    elif r == 0x3:  # UV
                        st["uv"] = (a & 0x3FFF, (a >> 32) & 0x3FFF)
                    elif r in (0x4, 0x5):   # XYZF2 / XYZ2
                        x = (a & 0xFFFF) / 16.0; y = ((a >> 32) & 0xFFFF) / 16.0
                        st["verts"].append((x, y, st["rgba"], st["uv"]))
                    elif r == 0xE:  # A+D
                        addr = b & 0xFF
                        if addr == 0x00: st["prim"] = a & 0x7FF; st["verts"] = []
                        elif addr == 0x01: st["rgba"] = (a & 0xFF, (a >> 8) & 0xFF, (a >> 16) & 0xFF, (a >> 24) & 0xFF)
                        elif addr == 0x4C: st["fbp"] = (a & 0x1FF, (a >> 16) & 0x3F)    # FRAME_1: base, width
                        elif addr in (0x04, 0x05):
                            st["verts"].append(((a & 0xFFFF) / 16.0, ((a >> 16) & 0xFFFF) / 16.0, st["rgba"], st["uv"]))
                    elif r == 0x0:
                        st["prim"] = a & 0x7FF; st["verts"] = []
            prims.append((st["prim"], list(st["verts"]), st["fbp"])); st["verts"] = []
        elif flg == 1:        # REGLIST
            for _ in range(nloop):
                for r in regs:
                    a = struct.unpack_from("<Q", data, q)[0]; q += 8
                    if r == 0x1: st["rgba"] = (a & 0xFF, (a >> 8) & 0xFF, (a >> 16) & 0xFF, (a >> 24) & 0xFF)
                    elif r in (0x4, 0x5): st["verts"].append(((a & 0xFFFF) / 16.0, ((a >> 16) & 0xFFFF) / 16.0, st["rgba"], st["uv"]))
                    elif r == 0x0: st["prim"] = a & 0x7FF; st["verts"] = []
            if (nloop * nreg) % 2: q += 8
            prims.append((st["prim"], list(st["verts"]), st["fbp"])); st["verts"] = []
        else:                 # IMAGE
            q += nloop * 16
for path, data in packets:
    try:
        gif(data)
    except struct.error:
        pass
print("primitive batches", len(prims))
import collections
xs = [v[0] for p, vs, fb in prims for v in vs]
if xs: print("x range %.0f..%.0f" % (min(xs), max(xs)))
ys = [v[1] for p, vs, fb in prims for v in vs]
if ys: print("y range %.0f..%.0f" % (min(ys), max(ys)))
out = []
for k, (p, vs, fb) in enumerate(prims):
    if vs:
        cx = sum(v[0] for v in vs) / len(vs); cy = sum(v[1] for v in vs) / len(vs)
        out.append((k, p & 7, (p >> 4) & 1, len(vs), round(cx), round(cy), vs[0][2]))
import pickle; pickle.dump(prims, open(sys.argv[1] + ".pkl", "wb"))
for r in out[:5]: print(r)
