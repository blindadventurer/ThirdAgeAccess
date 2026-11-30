r"""goals.py: the objects the game draws on the minimap as current goals (flag 0x80000 at +0x98, pool by +0x70), TEST copy.
  python -I tools\goals.py
"""
import os, struct, sys, tempfile
os.environ.setdefault('THIRDAGE_ACCESS_DEVPORT', '27151')
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from tdev import ask  # noqa: E402
path = os.path.join(tempfile.gettempdir(), 'tta_goals.bin')
ask('dumpram ' + path)
r = open(path, 'rb').read()
u = lambda a: struct.unpack_from('<I', r, a & 0x1ffffff)[0]
f = lambda a: struct.unpack_from('<f', r, a & 0x1ffffff)[0]
tab = u(0x3dff84) & 0x1ffffff
names = {}
for k in range(u(tab + 12)):
    i, raw = struct.unpack_from('<I28s', r, tab + 16 + k * 32)
    names[i] = raw.split(b'\0')[0].decode('latin-1')
n, seen = u(0x3bad18), 0
while n and seen < 2000:
    seen += 1
    if u(n + 0x98) & 0x80000:
        print('%-28s pos %.1f %.1f %.1f' % (names.get(u(n + 0x84), '?'), f(n + 0x50), f(n + 0x54), f(n + 0x58)))
    n = u(n + 0x70)
print(seen, 'objects checked')
