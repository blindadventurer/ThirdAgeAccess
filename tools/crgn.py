r"""crgn.py: the trigger region boxes of a level pack (research: Cact 'aRSL' -> Crgn index).

  python -I tools\crgn.py PACK NAME...     e.g. e02c03 Trigger_SEvillage Trigger_To_SEvillage1
Prints the trigger's Cact record (u32 words and floats) and the Crgn resource head, to read the box layout.
"""
import importlib.util
import os
import struct
import sys

spec = importlib.util.spec_from_file_location(
    'tta_textures', r'C:\Games\TheThirdAge\TLOTR_TTA_Recomp_Bozo\source\tools\tta_textures.py')
tt = importlib.util.module_from_spec(spec)
spec.loader.exec_module(tt)
DISC = r'C:\Games\TheThirdAge\TLOTR_TTA_Recomp_Bozo\build\disc\DATA\GAME'


def main():
    pack = sys.argv[1].lower()
    data = open(os.path.join(DISC, pack[:4].upper(), pack.upper() + '.SCP'), 'rb').read()
    res = {}
    for r in tt.scp_resources(data):
        res.setdefault(r['type'].strip(), []).append(tt.resource_payload(r))
    print({k: len(v) for k, v in res.items()})
    names = {}
    for p in res.get('Cnam', []):
        n = struct.unpack_from('<I', p, 12)[0]
        for k in range(n):
            i, raw = struct.unpack_from('<I28s', p, 16 + k * 32)
            names[i] = raw.split(b'\0')[0].decode('latin-1')
    want = {i for i, n in names.items() if n in sys.argv[2:]}
    for p in res.get('Cact', []):
        o = 0
        while True:
            o = p.find(b'TCAt', o)
            if o < 0:
                break
            sz, eid, cls = struct.unpack_from('<III', p, o + 4)
            if eid in want:
                rec = p[o:o + min(sz, 0x200)]
                print(names[eid], 'class %x size %d' % (cls, sz))
                for q in range(0, len(rec) - 3, 16):
                    w = struct.unpack_from('<%dI' % min(4, (len(rec) - q) // 4), rec, q)
                    f = struct.unpack_from('<%df' % len(w), rec, q)
                    print('   +%03x  %s   %s   %s' % (q, ' '.join('%08x' % v for v in w),
                                                   ' '.join('%10.3f' % v for v in f), rec[q:q + 16]))
            o += 4
    for p in res.get('Crgn', [])[:1]:
        print('Crgn', len(p), 'bytes')
        for q in range(0, 0x100, 16):
            w = struct.unpack_from('<4I', p, q)
            print('   +%03x  %s   %s' % (q, ' '.join('%08x' % v for v in w), ' '.join('%10.3f' % v for v in struct.unpack_from('<4f', p, q))))


main()
