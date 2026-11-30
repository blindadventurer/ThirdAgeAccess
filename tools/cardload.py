"""cardload.py: load a memory-card save in the DEV emulator (tools\\pcsx2_dev) and keep it as a PCSX2 savestate slot.

  python -I tools\\cardload.py CARD_SLOT STATE_SLOT     e.g. cardload.py 2 9  (card save 2 -> savestate slot 9)

Starts the dev PCSX2 (the dev host must already run in attach mode: dev server 27152), waits for the title's
"Load Game", opens it, moves to CARD_SLOT, loads, waits for free walking and saves PCSX2 slot STATE_SLOT over PINE.
Ends with the dev PCSX2 still running.
"""
import os
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LOG = os.path.join(ROOT, 'tools', 'pcsx2_dev', 'access', 'access.log')
os.environ['THIRDAGE_ACCESS_DEVPORT'] = '27152'
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import tdev  # noqa: E402


def ask(c):
    try:
        return tdev.ask(c)
    except OSError:
        return ''


def spoken(n=1):
    lines = [l for l in open(LOG, encoding='utf-8', errors='replace') if 'SPEAK' in l]
    return ' | '.join(l.split('text=')[-1].strip() for l in lines[-n:])


def press(b, wait=3.0):
    ask('pad %s 8' % b)
    time.sleep(wait)
    print('  %s -> %s' % (b, spoken()))


def main():
    card, state = int(sys.argv[1]), int(sys.argv[2])
    dev = os.path.join(ROOT, 'tools', 'dev.py')
    subprocess.run([sys.executable, '-I', dev, 'start'], check=True)
    t0 = time.time()
    while time.time() - t0 < 120 and 'Load Game' not in spoken():
        time.sleep(2)
    press('CROSS', 4)
    for _ in range(card - 1):
        press('DOWN', 1.5)
    press('CROSS', 5)
    t0 = time.time()
    while time.time() - t0 < 120:
        m = ask('mode').strip()
        if m == 'explore':
            break
        if m in ('message', 'menu'):
            press('CROSS', 4)
        time.sleep(2)
    print('state:', ask('state').strip()[:100])
    subprocess.run([sys.executable, '-I', dev, 'save', str(state)], check=True)
    print('saved PCSX2 slot', state)


if __name__ == '__main__':
    main()
