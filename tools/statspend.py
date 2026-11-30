r"""statspend.py: on the Stats screen of the Start menu (already open, first character shown), spend every character's
free points by a plan, commit, and go to the next character with R1. Rows: Strength 0, Spirit 1, Const 2, Speed 3,
Dexterity 4 (Up/Down move, Right adds a point; extra presses do nothing once the points are gone).

  python -I tools\statspend.py [DEVPORT] [CHARACTERS]
Plan per character: Dexterity 40 %, Strength 30 %, Speed 30 % (Idrial: Spirit 50 %, Dexterity 30 %, Speed 20 %).
The points are read from the screen's big number only through the log, so the script simply presses Right 60 times
spread by the plan's shares, then Cross and Cross on "Commit Changes?" (Yes is the first answer).
"""
import os
import sys
import time

if len(sys.argv) > 1:
    os.environ['THIRDAGE_ACCESS_DEVPORT'] = sys.argv[1]
os.environ.setdefault('THIRDAGE_ACCESS_DEVPORT', '27152')
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from tdev import ask  # noqa: E402

COUNT = int(sys.argv[2]) if len(sys.argv) > 2 else 4
START = int(sys.argv[3]) if len(sys.argv) > 3 else 0  # the plan of the character shown first
PLANS = [{4: 24, 0: 18, 3: 18}, {1: 30, 4: 18, 3: 12}, {4: 24, 1: 18, 0: 18}, {4: 24, 0: 18, 3: 18}]  # Hadhod: Spirit too (Flaming Fury)


def press(b, n=1, wait=0.35):
    for _ in range(n):
        ask('pad %s 4' % b)
        time.sleep(wait)


def stat_lines():
    return [l for l in ask('log 40').splitlines() if 'iStat.UpdateAbilityItem' in l]


for c in range(COUNT):
    plan = PLANS[(c + START) % len(PLANS)]
    row = 0
    press('UP', 6)  # to Strength
    for target, n in plan.items():  # in the plan's order: Dexterity (to hit) first
        press('DOWN' if target > row else 'UP', abs(target - row))
        row = target
        press('RIGHT', n, 0.25)
    print('character', c, (stat_lines() or ['-'])[-1].split('label=')[-1][:60], flush=True)
    press('CROSS', 1, 0.8)  # "Commit Changes?"
    press('CROSS', 1, 0.8)  # Yes
    press('R1', 1, 0.8)
print('done', flush=True)
