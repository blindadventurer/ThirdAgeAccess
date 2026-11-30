r"""scpdump.py: list and extract the resources of a level pack (.SCP) from the extracted disc.

  python -I tools\scpdump.py SCP                    resource types with counts, and the STOC table of contents
  python -I tools\scpdump.py SCP TYPE [OUTDIR]      write every resource of a type (e.g. LuaS) to OUTDIR
Uses the port's own chunk reader (source\tools\tta_textures.py: scp_resources, resource_payload).
"""
import collections
import importlib.util
import os
import struct
import sys

PORT_TOOLS = r'C:\Games\TheThirdAge\TLOTR_TTA_Recomp_Bozo\source\tools\tta_textures.py'
spec = importlib.util.spec_from_file_location('tta_textures', PORT_TOOLS)
tt = importlib.util.module_from_spec(spec)
spec.loader.exec_module(tt)


def stoc(data):
    """STOC chunks: 32-byte entries {name, offset, size} from +0x38 (port RECOMP_NOTES)."""
    out = []
    o = 0
    while True:
        o = data.find(b'COTS', o)
        if o < 0:
            break
        sz = struct.unpack_from('<I', data, o + 4)[0]
        for e in range(o + 0x38, min(o + sz, len(data)) - 31, 32):
            raw = data[e:e + 32]
            name = raw[:24].split(b'\0')[0]
            if name and all(32 <= c < 127 for c in name):
                off, size = struct.unpack_from('<II', raw, 24)
                out.append((name.decode(), off, size))
        o += 4
    return out


def main():
    data = open(sys.argv[1], 'rb').read()
    res = list(tt.scp_resources(data))
    if len(sys.argv) == 2:
        c = collections.Counter(r['type'] for r in res)
        for t, n in sorted(c.items()):
            print('%-6s %d' % (t, n))
        for name, off, size in stoc(data):
            print('STOC', name, hex(off), size)
        return
    want = sys.argv[2]
    out = sys.argv[3] if len(sys.argv) > 3 else '.'
    os.makedirs(out, exist_ok=True)
    for r in res:
        if r['type'].strip() == want.strip():
            p = tt.resource_payload(r)
            path = os.path.join(out, '%s_%d.bin' % (want.strip(), r['idx']))
            open(path, 'wb').write(p)
            print(path, len(p))


main()
