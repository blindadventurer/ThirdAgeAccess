"""hdkill.py SECONDS [SPARE...]: test only, dev emulator (27152). Presses Cross every 2 s and holds every type-0x0D
actor in the battle table or under the cursor at 1 health, except SPARE actors (guests like Legolas, hex)."""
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
    return '0 0 0 0'

def r32(a):
    return int(ask('r32 0x%x' % a).split()[-1], 16)

spare = {int(x, 16) for x in sys.argv[2:]}
end = time.time() + float(sys.argv[1])
while time.time() < end:
    actors = [r32(0x3a5580 + i * 0x18 + 8) for i in range(12)]
    n = r32(0x3a5b40)
    actors += [r32(0x3a5b44 + 4 * k) for k in range(min(n, 4))]
    for a in actors:
        if 0x100000 <= a < 0x2000000 and a not in spare and r32(a + 0x88) == 0x0d:
            rec = r32(a + 0xaa0)
            nm = ask('str 0x%x' % (rec + 0x10)) if 0x100000 <= rec < 0x2000000 else ''
            if any(g in nm for g in ('legolas', 'gimli', 'aragorn', 'gandalf', 'faramir', 'eowyn', 'theoden')):
                continue
            h = r32(a + 0x9c)
            if 1 < h < 1000000:
                ask('w32 0x%x 1' % (a + 0x9c))
    m = ask('mode').strip()
    st = ask('state').split()[3]
    ask('pad START 6' if st == '1' else 'pad CROSS 6')
    time.sleep(2)
