r"""levelmaps.py: full maps of every level from the extracted disc (NOTEBOOK "LEVEL PACKS GIVE THE WHOLE LEVEL").

  python -I tools\levelmaps.py [OUTDIR]        (default mod\maps; research copies in research\scp\<pack>\)
For each level pack (DATA\GAME\E0xC\*.SCP) and each names table ('Cnam') in it, the level key the mod uses
(nav.cpp: the names count, then the two lowest ids' names, "1043_Enc01_Ambush_E1C4_Enc02_DrumGob_E1C4") and:
  <key>.coll   the whole level's collision: 'TCOL', u32 version 1, u32 block count, per block u32 vertex count,
               u32 triangle count, float x y z per vertex, u16 x 3 per triangle (padded to 4 bytes)
  <key>.trig   one line per trigger (Cact class 0xaf0): name, id, x, y, z, flags
  <key>.ents   one line per entity record: name, id, class, x, y, z
and research\scp\<pack>\level.lua.txt (the level script as pseudo-code, tools\lua40.py).
"""
import importlib.util
import os
import struct
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DISC = r'C:\Games\TheThirdAge\TLOTR_TTA_Recomp_Bozo\build\disc\DATA\GAME'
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


def names_of(p):
    names, o = {}, 16
    while o + 32 <= len(p):
        i = struct.unpack_from('<I', p, o)[0]
        names[i] = p[o + 4:o + 32].split(b'\0')[0].decode('latin-1')
        o += 32
    return names


def safe(key):
    return ''.join(c if c.isalnum() or c in '-_' else '_' for c in key)


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'mod', 'maps')
    os.makedirs(out, exist_ok=True)
    packs = []
    for d in sorted(os.listdir(DISC)):
        full = os.path.join(DISC, d)
        if os.path.isdir(full):
            packs += [os.path.join(full, f) for f in sorted(os.listdir(full)) if f.upper().endswith('.SCP')]
    for pack in packs:
        name = os.path.splitext(os.path.basename(pack))[0]
        data = open(pack, 'rb').read()
        blocks, cnams, ents, lua = [], [], [], None
        for r in tt.scp_resources(data):
            t = r['type'].strip()
            if t not in ('coll', 'Cnam', 'Cact', 'LuaS'):
                continue
            p = tt.resource_payload(r)
            if t == 'coll':
                blocks += list(pscd_blocks(p))
            elif t == 'Cnam':
                cnams.append(names_of(p))
            elif t == 'LuaS':
                lua = p
            elif p[:4] == b'TCAt' and len(p) >= 0x1c:
                _, i, c = struct.unpack_from('<III', p, 4)
                x, y, z = struct.unpack_from('<3f', p, 0x10)
                fl = struct.unpack_from('<I', p, 0x1c)[0] if len(p) >= 0x20 else 0
                ents.append((i, c, x, y, z, fl))
        research = os.path.join(ROOT, 'research', 'scp', name.lower())
        os.makedirs(research, exist_ok=True)
        if lua:
            open(os.path.join(research, 'LuaS.bin'), 'wb').write(lua)
            with open(os.path.join(research, 'level.lua.txt'), 'w', encoding='utf-8') as f:
                subprocess.run([sys.executable, '-I', os.path.join(ROOT, 'tools', 'lua40.py'),
                                os.path.join(research, 'LuaS.bin')], stdout=f, check=False)
        coll = bytearray(b'TCOL' + struct.pack('<II', 1, len(blocks)))
        ntri = 0
        for nv, nt, vb, ib in blocks:
            coll += struct.pack('<II', nv, nt) + vb + ib + (b'\0\0' if len(ib) % 4 else b'')
            ntri += nt
        for names in cnams:
            ids = sorted(names)
            key = safe(str(len(names)) + ''.join('_' + names[i] for i in ids[:2]))
            open(os.path.join(out, key + '.coll'), 'wb').write(coll)
            with open(os.path.join(out, key + '.trig'), 'w', encoding='utf-8') as f:
                for i, c, x, y, z, fl in sorted(ents, key=lambda e: names.get(e[0], '')):
                    if c == 0xaf0:
                        f.write('%s\t%d\t%.2f\t%.2f\t%.2f\t0x%x\n' % (names.get(i, '?'), i, x, y, z, fl))
            with open(os.path.join(out, key + '.ents'), 'w', encoding='utf-8') as f:
                for i, c, x, y, z, fl in sorted(ents, key=lambda e: names.get(e[0], '')):
                    f.write('%s\t%d\t%d\t%.2f\t%.2f\t%.2f\n' % (names.get(i, '?'), i, c, x, y, z))
            print('%-7s %-60s %3d blocks %6d triangles %4d triggers %5d entities' % (
                name, key, len(blocks), ntri, sum(1 for e in ents if e[1] == 0xaf0), len(ents)), flush=True)
        if not cnams:
            print(name, 'no names table: skipped (%d blocks)' % len(blocks))


main()
