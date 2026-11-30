r"""trigwalk.py: walk the TEST copy's hero to a named trigger or object with the mod's walker, again and again until
he stands within 4 m of it or the time runs out. Battles: Cross is pressed while the game is in battle mode.
Films and messages: Cross every few seconds.

  python -I tools\trigwalk.py NAME X Z [MINUTES]      (X Z: the trigger's position, from tools\triggers.py)
"""
import math
import os
import sys
import time

os.environ.setdefault('THIRDAGE_ACCESS_DEVPORT', '27151')
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from tdev import ask  # noqa: E402


def hero():
    s = ask('state').split()
    i = s.index('pos')
    return float(s[i + 1]), float(s[i + 3])


def main():
    name, tx, tz = sys.argv[1], float(sys.argv[2]), float(sys.argv[3])
    minutes = float(sys.argv[4]) if len(sys.argv) > 4 else 20
    end = time.time() + minutes * 60
    last_walk = 0
    while time.time() < end:
        x, z = hero()
        d = math.hypot(x - tx, z - tz)
        mode = ask('mode').strip()
        if d < 4:
            print(time.strftime('%H:%M:%S'), 'arrived, %.1f m' % d, flush=True)
            return
        if mode == 'explore':
            if time.time() - last_walk > 90 or 'WALK end' in ask('log 3'):
                print(time.strftime('%H:%M:%S'), 'walk, %.0f m, hero %.1f %.1f: %s' % (d, x, z, ask('walktrig ' + name)),
                      flush=True)
                last_walk = time.time()
        elif mode in ('battle', 'message', 'film', 'menu', 'other'):
            ask('pad CROSS 6')
            last_walk = 0
        time.sleep(4)
    print(time.strftime('%H:%M:%S'), 'time out', flush=True)


main()
