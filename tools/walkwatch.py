r"""walkwatch.py: start the mod's own walk to a trigger (dev "walktrig NAME") and keep it going: fights (Cross on the
battle menu only), messages, the Start menu; never presses on the title screen. Prints the hero every few seconds and
the walker's key log lines; stops on arrival within 3 m of the target or after SECONDS.

  python -I tools\walkwatch.py DEVPORT NAME X Z [SECONDS]
"""
import os
import sys
import time

os.environ['THIRDAGE_ACCESS_DEVPORT'] = sys.argv[1]
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from tdev import ask  # noqa: E402

NAME, X, Z = sys.argv[2], float(sys.argv[3]), float(sys.argv[4])
LIMIT = float(sys.argv[5]) if len(sys.argv) > 5 else 600


def r32(a):
    return int(ask('r32 0x%x' % a).split()[-1], 16)


def pos():
    s = ask('state').split()
    return [round(float(v), 1) for v in s[9:12]], s[3]


for c in ('god 1', 'kill 1', 'calm 1'):
    ask(c)
print(ask('walktrig ' + NAME), flush=True)
t0 = time.time()
seen = 0
lastp = None
while time.time() - t0 < LIMIT:
    m = ask('mode').strip()
    p, st = pos()
    if st == '2':
        print('title screen: stop', flush=True)
        break
    if m != 'explore':
        startmenu = r32(0x3b29a0 + 0x24) != 0
        if startmenu:
            ask('pad START 4')
        elif r32(0x3b1064 - 0x0c) == 1 or m == 'message':
            ask('pad CROSS 4')
    if (X - p[0]) ** 2 + (Z - p[2]) ** 2 < 9:
        print(round(time.time() - t0), 'ARRIVED', p, flush=True)
        break
    if p != lastp and round(time.time() - t0) % 10 < 2:
        print(round(time.time() - t0), m, p, flush=True)
        lastp = p
    for line in ask('log 40').splitlines():
        stamp = line[:12]
        if line > '' and stamp > str(seen) and ('WALK start' in line or 'zones changed' in line or 'dead end' in line
                                               or 'WALK end' in line or 'COLL' in line or 'zone link' in line):
            pass
    time.sleep(1.5)
print('end', pos(), flush=True)
