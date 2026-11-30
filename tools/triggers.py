"""triggers.py: list the level's trigger handles (Trig_*, AT_*) with positions from a RAM dump (US port addresses).

  python -I tools\\triggers.py RAM.bin [NAME_FILTER]
Handles: signature 0x00020AF0 at +0x24, name id at +4, placement blob pointer at +0x1C, position at blob+0x70
(NOTEBOOK, Trigger handles). Names from the level's "manC" table pointed to by 0x3dff84.
"""
import struct
import sys

import numpy as np

ram = open(sys.argv[1], 'rb').read()
filt = sys.argv[2].lower() if len(sys.argv) > 2 else ''
w = np.frombuffer(ram, dtype='<u4')


def u32(a):
    return struct.unpack_from('<I', ram, a & 0x1ffffff)[0]


tab = u32(0x3dff84) & 0x1ffffff
count = u32(tab + 12)
names = {}
for k in range(count):
    i, raw = struct.unpack_from('<I28s', ram, tab + 16 + k * 32)
    names[i] = raw.split(b'\0')[0].decode('latin-1')
rows = []
for i in np.nonzero(w == 0x00020AF0)[0]:
    h = i * 4 - 0x24
    nid, blob = u32(h + 4), u32(h + 0x1C) & 0x1ffffff
    if nid not in names or not (0x100000 <= blob < 0x2000000):
        continue
    x, y, z = struct.unpack_from('<3f', ram, blob + 0x70)
    n = names[nid]
    # the trigger object (Ghidra 0x1b6498, the trigger's fire): +0x10 the level script's scripts[] index run on
    # entry, +0x20 flags: bit 0 set once it has fired, bit 2 = fires again every time (zone and camera triggers)
    script, flags = u32(h + 0x10), u32(h + 0x20)
    if filt in n.lower():
        rows.append((n, x, y, z, h, script, flags))
for n, x, y, z, h, script, flags in sorted(rows):
    state = 'repeat' if flags & 4 else 'fired' if flags & 1 else 'ready'
    print('%-32s %8.1f %7.1f %8.1f   handle %08x script %d %s' % (n, x, y, z, h, script, state))
print(len(rows), 'handles')
