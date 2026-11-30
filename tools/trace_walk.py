"""trace_walk.py: on the TEST copy, teleport, walk to a scanner entry with the mod's walker, sample the hero.

  python -I tools\\trace_walk.py X Y Z NAME_PART SECONDS
Selects the quest-marker category, steps PageDown until the spoken entry contains NAME_PART, presses End, then logs the
hero position every 0.5 s (and the walker's speech) until the walk ends or SECONDS pass.
"""
import os
import sys
import time

os.environ.setdefault('THIRDAGE_ACCESS_DEVPORT', '27151')
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from tdev import ask  # noqa: E402


def speech():
    lines = [l for l in ask('log 40').split('\n') if 'SPEAK' in l]
    return lines[-1].split('text=', 1)[-1] if lines else ''


def pos():
    p = ask('state').split()
    return tuple(float(v) for v in p[9:12])


def main():
    x, y, z, want, secs = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4], float(sys.argv[5])
    sys.stdout.reconfigure(encoding='utf-8')
    ask('tp %s %s %s' % (x, y, z))
    time.sleep(2)
    for _ in range(3):
        ask('key cat_next')
    for _ in range(12):
        ask('key next')
        if want.lower() in speech().lower():
            break
    print('target:', speech())
    ask('key walk')
    time.sleep(0.3)
    print('walk:', speech())
    t0 = time.time()
    last = ''
    while time.time() - t0 < secs:
        time.sleep(0.5)
        s = speech()
        p = pos()
        print('%5.1f  %8.2f %7.2f %8.2f  %s' % (time.time() - t0, p[0], p[1], p[2], s if s != last else ''), flush=True)
        last = s
        if s.startswith(('Пришли', 'Застрял', 'Не могу', 'Слишком долго')):
            break


main()
