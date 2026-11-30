r"""settle.py: bring the dev game back to free walking: fights (Cross on the battle menu only), messages (Cross),
the Start menu (START). Never presses on the title screen (state 2): a Cross there starts a new game (19:35).

  python -I tools\settle.py DEVPORT [SECONDS]
"""
import os
import sys
import time

os.environ['THIRDAGE_ACCESS_DEVPORT'] = sys.argv[1]
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from tdev import ask  # noqa: E402

LIMIT = float(sys.argv[2]) if len(sys.argv) > 2 else 300


def r32(a):
    return int(ask('r32 0x%x' % a).split()[-1], 16)


t0 = time.time()
last = None
ask('god 1')
ask('kill 1')
ask('calm 1')
while time.time() - t0 < LIMIT:
    st = ask('state').split()[3]
    m = ask('mode').strip()
    startmenu = r32(0x3b29a0 + 0x24) != 0  # iMain object (NOTEBOOK: +0x24 != 0 while the Start menu is open)
    battle = r32(0x3b1064 - 0x0c) == 1 and m != 'explore' and not startmenu  # Menu0 built
    key = (st, m, battle, startmenu)
    if key != last:
        print(round(time.time() - t0), 'state', st, m, 'battle' if battle else '', 'startmenu' if startmenu else '',
              flush=True)
        last = key
    if st == '2':
        print('title screen: stop')
        break
    if m == 'explore':
        print('walking')
        break
    if startmenu and m == 'menu':
        ask('pad START 4')
    elif battle or m == 'message':
        ask('pad CROSS 4')
    time.sleep(1.5)
