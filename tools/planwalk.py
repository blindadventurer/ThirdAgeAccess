r"""planwalk.py: walk the hero to a point along the mod's collision plan, by world headings (dev "plan X Y Z pts"
then "head DEG FRAMES" toward each waypoint). For hand tests where a trigger name is missing.

  python -I tools\planwalk.py DEVPORT X Y Z [SECONDS]
Prints the hero position every step; stops on arrival (1.2 m), on a non-walking mode, or after SECONDS (90).
"""
import math
import os
import sys
import time

os.environ['THIRDAGE_ACCESS_DEVPORT'] = sys.argv[1]
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from tdev import ask  # noqa: E402

X, Y, Z = (float(v) for v in sys.argv[2:5])
LIMIT = float(sys.argv[5]) if len(sys.argv) > 5 else 90.0


def pos():
    s = ask('state').split()
    return [float(v) for v in s[9:12]]


def plan():
    out = ask('plan %g %g %g pts' % (X, Y, Z)).splitlines()
    pts = []
    for line in out[1:]:
        try:
            pts.append([float(v) for v in line.split()[:3]])
        except ValueError:
            pass
    return out[0], pts


t0 = time.time()
head, pts = plan()
print(head, flush=True)
replanned = time.time()
last = None
last_mode = 'explore'
while time.time() - t0 < LIMIT:
    m = ask('mode').strip()
    if m != 'explore':
        # fights and messages on the way: Cross on the battle menu (Menu0 built, 0x3b1064 - 0xc) or a message only;
        # never on the title screen (state 2: a Cross there starts a new game)
        st = ask('state').split()[3]
        if st == '2':
            print('title screen: stop', flush=True)
            break
        built = int(ask('r32 0x%x' % (0x3b1064 - 0x0c)).split()[-1], 16) == 1
        startmenu = int(ask('r32 0x%x' % (0x3b29a0 + 0x24)).split()[-1], 16) != 0
        if startmenu:
            ask('pad START 4')
        elif built or m == 'message':
            ask('pad CROSS 4')
        if m != last_mode:
            print(round(time.time() - t0), 'mode', m, flush=True)
        last_mode = m
        time.sleep(1.5)
        replanned = 0
        continue
    last_mode = m
    p = pos()
    if math.hypot(X - p[0], Z - p[2]) < 1.2:
        print('arrived', [round(v, 1) for v in p], flush=True)
        break
    while pts and math.hypot(pts[0][0] - p[0], pts[0][2] - p[2]) < 1.0:
        pts.pop(0)
    if not pts or time.time() - replanned > 6:
        head, pts = plan()
        replanned = time.time()
        if not pts:
            pts = [[X, Y, Z]]
    a = pts[0]
    ask('head %d 12' % (math.degrees(math.atan2(a[0] - p[0], a[2] - p[2])) % 360))
    if last is None or math.hypot(p[0] - last[0], p[2] - last[2]) > 1.5:
        print(round(time.time() - t0), [round(v, 1) for v in p], flush=True)
        last = p
    time.sleep(0.35)
print('end', [round(v, 1) for v in pos()], head, flush=True)
