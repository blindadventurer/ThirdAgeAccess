"""resultwatch.py: on the TEST copy, wait for a battle's results screens and dump the game RAM while they show.

  python -I tools\\resultwatch.py OUT_PREFIX [COUNT]
Polls the dev server; once the hero is in the battle arena (y below -300) and the game state is not 3 (the fight is
over: results screens), writes COUNT dumps (default 6) about 0.6 s apart with the mod's dumpram (inside the game,
instant): OUT_PREFIX_1.bin ... and prints the game strings seen with each.
"""
import os
import sys
import time

os.environ.setdefault('THIRDAGE_ACCESS_DEVPORT', '27151')
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from tdev import ask  # noqa: E402


def main():
    prefix, count = sys.argv[1], int(sys.argv[2]) if len(sys.argv) > 2 else 6
    t0 = time.time()
    while time.time() - t0 < 3600:
        if 'rwrd_exptitle' in ask('strings 10'):  # the results title was just looked up
            break
        time.sleep(0.25)
    else:
        print('no results screen within an hour')
        return
    for k in range(1, count + 1):
        path = os.path.abspath('%s_%d.bin' % (prefix, k))
        print(k, ask('dumpram ' + path).strip(), ask('state').strip(), flush=True)
        print('   ', ' | '.join(l.split('= ', 1)[-1] for l in ask('strings 6').split('\n') if '=' in l), flush=True)
        time.sleep(0.35)


main()
