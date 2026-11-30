r"""talkaround.py: at the hero's spot, face 8 headings in turn and press Cross after each (find an NPC to talk to).
Prints any new spoken line after each Cross.   python -I tools\talkaround.py [DEVPORT]
"""
import os
import sys
import time

if len(sys.argv) > 1:
    os.environ['THIRDAGE_ACCESS_DEVPORT'] = sys.argv[1]
os.environ.setdefault('THIRDAGE_ACCESS_DEVPORT', '27151')
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from tdev import ask  # noqa: E402


def last_speech():
    lines = [l for l in ask('log 30').splitlines() if 'SPEAK' in l]
    return lines[-1].split('text=', 1)[-1] if lines else ''


for deg in range(0, 360, 45):
    ask('head %d 8' % (deg - 180))
    time.sleep(0.4)
    before = last_speech()
    ask('pad CROSS 8')
    time.sleep(1.5)
    now = last_speech()
    print(deg - 180, ask('mode').strip(), now[:120] if now != before else '-', flush=True)
    if ask('mode').strip() != 'explore':
        for _ in range(6):
            ask('pad CROSS 8')
            time.sleep(1.2)
            print('   ', last_speech()[:120], flush=True)
        break
