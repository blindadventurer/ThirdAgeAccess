"""walktest_port.py: autowalk to every object of a scanner category, on the TEST copy (dev port 27151).

  python -I tools\\walktest_port.py CATEGORY_STEPS [MINUTES_EACH] [START_X START_Y START_Z]
CATEGORY_STEPS: how many Ctrl+PageDown from "Всё" (1 chests, 2 save points, 3 quests, 4 zone links).
For each entry: teleport to the start, select the entry with PageDown, press End; battles are fought with Cross
(run the copy with TTA_CHEATS=hp,kill), films skipped with Start, messages closed with Cross. Logs the walk's own
lines and the result per target to research\\port\\walktest.log.
"""
import os
import sys
import time

os.environ.setdefault('THIRDAGE_ACCESS_DEVPORT', '27151')
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from tdev import ask  # noqa: E402

ENDS = ('Пришли', 'Застрял', 'Не могу', 'Почти пришли', 'Слишком долго', 'Цель пропала', 'Пауза')


def main():
    steps = int(sys.argv[1])
    each = float(sys.argv[2]) if len(sys.argv) > 2 else 6
    start = sys.argv[3:6] if len(sys.argv) > 5 else ['-214.9', '-39.1', '-181.9']
    out = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'research', 'port', 'walktest.log'), 'a',
               encoding='utf-8')

    def log(s):
        line = time.strftime('%H:%M:%S ') + s
        print(line, flush=True)
        out.write(line + '\n')
        out.flush()

    def settle():
        for _ in range(120):
            m = ask('mode').strip()
            if m == 'explore':
                return True
            ask('pad START 4' if m == 'film' else 'pad CROSS 4')
            time.sleep(0.5)
        return False

    def last_speech():
        lines = [l for l in ask('log 40').split('\n') if 'SPEAK' in l]
        return lines[-1].split('text=', 1)[-1] if lines else ''

    ask('tp %s %s %s' % tuple(start))
    time.sleep(2)
    settle()
    for _ in range(steps):
        ask('key cat_next')
    total = int(last_speech().split(',')[-1])
    log('category %s, %d entries' % (last_speech(), total))
    for k in range(total):
        ask('tp %s %s %s' % tuple(start))
        time.sleep(2)
        settle()
        ask('key cat_next')    # a category change rebuilds the list from the start position: next, then back
        ask('key cat_prev')
        for _ in range(k + 1):  # the category stays chosen; PageDown from the start of the list
            ask('key next')
        target = last_speech()
        ask('key walk')
        time.sleep(0.5)
        log('target %d: %s -> %s' % (k + 1, target, last_speech()))
        t0 = time.time()
        result = 'timeout'
        while time.time() - t0 < each * 60:
            time.sleep(2)
            s = last_speech()
            if any(s.startswith(e) for e in ENDS):
                result = s
                break
            if ask('mode').strip() != 'explore':
                ask('pad CROSS 4')
        pos = ' '.join(ask('state').split()[9:12])
        log('  result after %.0f s: %s (hero at %s)' % (time.time() - t0, result, pos))
        if result == 'timeout':
            ask('key walk')


if __name__ == '__main__':
    main()
