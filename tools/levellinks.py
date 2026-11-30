r"""levellinks.py: the level's teleport links from a RAM dump of the running level and its script.

  python -I tools\levellinks.py RAM.bin
The dump gives each trigger's scripts[] index (trigger object +0x10, tools\triggers.py) and the level key (names
table); research\scp\<pack>\level.lua.txt gives each script's body. A script with SendMsg(.., 7, 0, 71, ID) moves the
hero to entity ID (a *_PIW placement; East Moria Cat2_TeleportTrig -> Mau_PIW, seen in game 2026-11-29). Writes
mod\maps\<key>.links: trigger name, trigger x y z, destination name, x y z (tab separated).
"""
import glob
import os
import re
import struct
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def main():
    dump = sys.argv[1]
    ram = open(dump, 'rb').read()
    tab = struct.unpack_from('<I', ram, 0x3dff84)[0] & 0x1ffffff
    count = struct.unpack_from('<I', ram, tab + 12)[0]
    names = {}
    for k in range(count):
        i, raw = struct.unpack_from('<I28s', ram, tab + 16 + k * 32)
        names[i] = raw.split(b'\0')[0].decode('latin-1')
    ids = sorted(names)
    key = ''.join(c if c.isalnum() or c in '-_' else '_' for c in str(count) + ''.join('_' + names[i] for i in ids[:2]))
    ents = {}
    with open(os.path.join(ROOT, 'mod', 'maps', key + '.ents'), encoding='utf-8') as f:
        for line in f:
            n, i, c, x, y, z = line.rstrip('\n').split('\t')
            ents[int(i)] = (n, float(x), float(y), float(z))
    lua = None
    for d in glob.glob(os.path.join(ROOT, 'research', 'scp', '*')):
        # the pack whose entity table is this level's: compare one trigger name of the level with the script text
        p = os.path.join(d, 'level.lua.txt')
        if os.path.exists(p) and os.path.exists(os.path.join(d, 'LuaS.bin')):
            text = open(p, encoding='utf-8').read()
            if lua is None or text.count('7, 0, 71,') and any(n in text for n in list(names.values())[:0]):
                pass
            if d.lower().endswith(PACKS.get(key[:4].rstrip('_'), '?')):
                lua = text
    if lua is None:
        sys.exit('no level script for ' + key)
    bodies = {}
    lines = lua.split('\n')
    start = None
    for k, l in enumerate(lines):
        if l.lstrip().startswith('function <closure'):
            start = k
        m = re.match(r'\s*scripts\[(\d+)\] = <closure', l)
        if m and start is not None:
            bodies[int(m.group(1))] = '\n'.join(lines[start:k])
    listing = subprocess.run([sys.executable, '-I', os.path.join(ROOT, 'tools', 'triggers.py'), dump],
                             capture_output=True, text=True, encoding='utf-8', errors='replace').stdout
    out = []
    for l in listing.splitlines():
        m = re.match(r'(\S+)\s+(\S+)\s+(\S+)\s+(\S+)\s+handle \S+ script (\d+) (\w+)', l)
        if not m:
            continue
        body = bodies.get(int(m.group(5)), '')
        for d in re.findall(r'7, 0, 71, (\d+)\)', body):
            dest = ents.get(int(d))
            if dest and (float(m.group(2)), float(m.group(3)), float(m.group(4))) != (0.0, 0.0, 0.0):  # unplaced
                out.append('%s\t%s\t%s\t%s\t%s\t%.2f\t%.2f\t%.2f' % (m.group(1), m.group(2), m.group(3), m.group(4),
                                                                      dest[0], dest[1], dest[2], dest[3]))
    # Eregion's paired doors: Trig_Teleport_A_to_B puts the hero by Trig_Teleport_B_to_A (7_to_8 at (103, -147)
    # carried him to (140, -172), by 8_to_7 at (139.2, -170.4); NOTEBOOK zone links). Their scripts only load zones.
    trig = {}
    for l in listing.splitlines():
        m = re.match(r'(\S+)\s+(\S+)\s+(\S+)\s+(\S+)\s+handle', l)
        if m:
            trig[m.group(1)] = m.group(2, 3, 4)
    for n, (x, y, z) in trig.items():
        m = re.match(r'(.*Teleport_)(\w+?)_to_(\w+)$', n)
        if m:
            back = trig.get('%s%s_to_%s' % (m.group(1), m.group(3), m.group(2)))
            if back and not any(o.startswith(n + '	') for o in out):
                out.append('%s	%s	%s	%s	%s	%s	%s	%s' % (n, x, y, z, '%s%s_to_%s' % (m.group(1), m.group(3),
                                                                                   m.group(2)), *back))
    path = os.path.join(ROOT, 'mod', 'maps', key + '.links')
    open(path, 'w', encoding='utf-8').write('\n'.join(out) + ('\n' if out else ''))
    print(path, len(out), 'links')
    for o in out:
        print('  ', o)


# level key prefix (names count) -> pack folder (tools\levelmaps.py output)
PACKS = {'1675': 'e01c01', '966': 'e01c02', '1043': 'e01c04', '916': 'e02c01', '1421': 'e02c03', '1041': 'e02c05',
         '1368': 'e03c01', '1072': 'e03c02', '1152': 'e03c03'}

main()
