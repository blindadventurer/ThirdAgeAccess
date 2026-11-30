"""battleprobe.py: on the dev emulator, walk to the game's goal (Delete) answering messages, until a battle with
at least N enemies shows its action list; then stop and print the participants. For target-choice research.
  python -I tools\battleprobe.py N [SECONDS]
"""
import os
import sys
import time
os.environ.setdefault('THIRDAGE_ACCESS_DEVPORT', '27152')
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import tdev  # noqa: E402


def words(cmd):
    return [int(w, 16) for line in tdev.ask(cmd).split('\n') for w in line.split(':', 1)[1].split()]


def enemies():
    out = []
    for i in range(12):
        a = words('r32 %#x 1' % (0x3a5580 + i * 0x18 + 8))[0]
        if not 0x100000 <= a < 0x2000000:
            break
        if words('r32 %#x 1' % (a + 0x88))[0] == 0x0D and words('r32 %#x 1' % (a + 0x9C))[0] > 0:
            out.append(a)
    return out


need = int(sys.argv[1])
limit = float(sys.argv[2]) if len(sys.argv) > 2 else 600
t0 = time.time()
last, still = None, 0
tdev.ask('kill 0'), tdev.ask('god 1'), tdev.ask('key goal')
while time.time() - t0 < limit:
    time.sleep(2)
    m = tdev.ask('mode').strip()
    if m == 'menu':
        e = enemies()
        if len(e) >= need:
            print('battle with', len(e), 'enemies:', ' '.join('%08x' % a for a in e))
            sys.exit(0)
        tdev.ask('kill 1')
        tdev.ask('pad CROSS 6')
    elif m in ('message', 'battle', 'other'):
        tdev.ask('pad CROSS 6')
    elif m == 'film':
        tdev.ask('pad START 6')
    elif m == 'explore':
        tdev.ask('kill 0')
        pos = tdev.ask('state').split('pos')[1].split()[:3]
        if pos == last:
            still += 1
            if still >= 3:  # standing 6 s: the walk ended or never started
                tdev.ask('key goal')
                still = 0
        else:
            still = 0
        last = pos
print('no such battle in time')
