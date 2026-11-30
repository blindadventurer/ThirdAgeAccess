"""menutour.py: on the TEST copy, open the Start menu and visit every tab, entering each screen and moving through it,
then print what the mod spoke (SPEAK) and logged (MENU) for each step; steps with no speech are the silent ones.

  python -I tools\\menutour.py
Tabs switch with R2 (port notes: L2/R2), Cross enters, Down moves, Circle backs out, Triangle closes.
"""
import os
import sys
import time

os.environ.setdefault('THIRDAGE_ACCESS_DEVPORT', '27151')
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from tdev import ask  # noqa: E402

seen = set()


def step(label, pad, wait=0.9):
    before = set(l for l in ask('log 60').split('\n'))
    ask('pad %s 6' % pad)
    time.sleep(wait)
    new = [l for l in ask('log 60').split('\n') if l not in before and ('SPEAK' in l or 'MENU' in l or 'MESSAGE' in l)]
    spoken = [l.split('text=', 1)[1] for l in new if 'SPEAK' in l]
    menus = [l.split('MENU', 1)[1][:110] for l in new if 'MENU' in l]
    print('%-22s %-9s -> %s' % (label, pad, ' | '.join(spoken) if spoken else '(SILENT) ' + ' ; '.join(menus)), flush=True)


def close_all():
    for _ in range(6):
        m = ask('mode').strip()
        if m == 'explore':
            return
        ask('pad CIRCLE 6' if m == 'message' else 'pad TRIANGLE 6')
        time.sleep(0.8)


def main():
    sys.stdout.reconfigure(encoding='utf-8')
    names = ['Menu', 'Stats', 'Equip', 'Use Item', 'Skills', 'Quests', 'Scenes', 'Options']
    only = [int(a) for a in sys.argv[1:]] or range(8)
    for tab in only:
        close_all()
        print('==== tab %d %s' % (tab, names[tab]))
        step('open Start', 'START', 1.5)
        for _ in range(tab):
            step('R2', 'R2', 1.0)
        for k in range(3):
            step('down %d' % k, 'DOWN')
        if tab != 1:  # Stats: Cross would commit stat changes
            step('enter', 'CROSS', 1.2)
            for k in range(3):
                step('in down %d' % k, 'DOWN')
            step('back', 'CIRCLE')
    close_all()
    print('mode', ask('mode').strip())


main()
