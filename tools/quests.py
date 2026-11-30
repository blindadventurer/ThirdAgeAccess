r"""quests.py: the quest table and each quest's state (0 not started, 1 started, 2 completed), read over the dev server.

  python -I tools\quests.py DEVPORT [CHAPTER]
Table *(0x3d48c4 count, 0x3d48c8 records of 0x50 bytes): +0 code text, +4 s16 index, +0x4f chapter; state byte at
0x3a6ce6 + index (NOTEBOOK "Quest states PROVEN").
"""
import os
import sys

os.environ['THIRDAGE_ACCESS_DEVPORT'] = sys.argv[1]
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from tdev import ask  # noqa: E402


def r32(a):
    return int(ask('r32 0x%x' % a).split()[-1], 16)


def r8(a):
    w = r32(a & ~3)
    return (w >> (8 * (a & 3))) & 0xff


count = r32(0x3d48c4)
table = r32(0x3d48c8)
want = sys.argv[2] if len(sys.argv) > 2 else None
for i in range(min(count, 120)):
    rec = table + i * 0x50
    code = r32(rec).to_bytes(4, 'little').decode('latin-1').strip('\0')
    if want and not code.startswith(want):
        continue
    idx = r32(rec + 4) & 0xffff
    print(code, idx, ['not started', 'started', 'completed'][r8(0x3a6ce6 + idx)] if r8(0x3a6ce6 + idx) < 3 else r8(0x3a6ce6 + idx))
