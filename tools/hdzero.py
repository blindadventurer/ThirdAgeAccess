"""hdzero.py [ROUNDS]: test only, dev emulator (27152). Sets every enemy of the battle table to 0 health and presses
Cross (10 frames) until the hero walks again; the game ends a fight on its next hit (NOTEBOOK "Ending a fight")."""
import os, sys, time
os.environ.setdefault('THIRDAGE_ACCESS_DEVPORT', '27152')
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from tdev import ask as _ask

def ask(c):
    for _ in range(5):
        try:
            return _ask(c)
        except OSError:
            time.sleep(1)
    return '0 0'

def r32(a):
    return int(ask('r32 0x%x' % a).split()[-1], 16)

for _ in range(int(sys.argv[1]) if len(sys.argv) > 1 else 60):
    m = ask('mode').strip()
    if m == 'explore':
        break
    if m == 'battle':
        for i in range(12):
            a = r32(0x3a5588 + i * 0x18)
            if not 0x100000 <= a < 0x2000000:
                break
            if r32(a + 0x88) == 0x0d and 0 < r32(a + 0x9c) < 1000000:
                ask('w32 %x 0' % (a + 0x9c))
    ask('pad CROSS 10')
    time.sleep(2)
print(ask('mode').strip(), ask('state')[:60])
