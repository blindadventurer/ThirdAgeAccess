r"""collfile.py: build a whole-level collision file from a level pack's 'coll' resources.

  python -I tools\collfile.py SCP OUT.bin
Each 'coll' resource holds 'PSCD' blocks: +0x30 u32 vertex count, +0x34 triangle count, +0x40 vertex offset,
+0x44 index offset (from the block start); vertices are float x, y, z in world metres, triangles u16 x 3.
PROVEN 2026-11-29 19:40: every Havok mesh subpart the mod reads in RAM (East Moria, 8 of them) equals one of these
blocks vertex for vertex (ratio 1, same coordinates), so the files are the game's own collision, the whole level
at once, while RAM only holds the zones streamed in.
OUT is shaped like a 32 MB RAM dump: the arrays from 0x100000 and, from 0x1000, one subpart descriptor per block
{vertex base, 12, vertex count, index base, 1, 6, triangle count} (the shape mod\src\collnav.cpp and
tools\subparts.py look for), so gridprobe.py, floorsat.py and subparts.py read it like a RAM dump.
"""
import importlib.util
import struct
import sys

spec = importlib.util.spec_from_file_location(
    'tta_textures', r'C:\Games\TheThirdAge\TLOTR_TTA_Recomp_Bozo\source\tools\tta_textures.py')
tt = importlib.util.module_from_spec(spec)
spec.loader.exec_module(tt)


def pscd_blocks(b):
    o = 0
    while True:
        o = b.find(b'PSCD', o)
        if o < 0:
            return
        nv, nt = struct.unpack_from('<II', b, o + 0x30)
        vo, io = struct.unpack_from('<II', b, o + 0x40)
        if 0 < nv < 65536 and 0 < nt < 200000 and o + io + nt * 6 <= len(b) and o + vo + nv * 12 <= len(b):
            yield nv, nt, b[o + vo:o + vo + nv * 12], b[o + io:o + io + nt * 6]
        o += 4


def main():
    data = open(sys.argv[1], 'rb').read()
    ram = bytearray(32 << 20)
    at, desc, n = 0x100000, 0x1000, 0
    for r in tt.scp_resources(data):
        if r['type'].strip() != 'coll':
            continue
        for nv, nt, vb, ib in pscd_blocks(tt.resource_payload(r)):
            ram[at:at + len(vb)] = vb
            vat = at
            at = (at + len(vb) + 15) & ~15
            ram[at:at + len(ib)] = ib
            iat = at
            at = (at + len(ib) + 15) & ~15
            struct.pack_into('<7I', ram, desc, vat, 12, nv, iat, 1, 6, nt)
            desc += 0x40
            n += 1
    open(sys.argv[2], 'wb').write(ram)
    print('%d blocks, arrays up to 0x%x' % (n, at))


main()
