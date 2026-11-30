"""regwalk.py: short self-check of the walker on the dev emulator (the bot's replacement since 2026-11-30).

  python -I tools\\regwalk.py SLOT [SECONDS] [--file STATE.p2s]

Loads dev PCSX2 savestate SLOT (or copies a bug state from access\\bugs into slot 40 and loads that), presses
Delete (walk to the game's current goal) through the dev server, answers what a player would (Cross for messages,
fights and results, Start for films) and waits for the walk to end. Prints the walk's spoken lines, the time, and how
often it was blocked. Needs the dev host running (THIRDAGE_ACCESS_DEVPORT=27152, dev.on). Uses dev kill/god so fights
stay short; never on the player's copy.
"""
import os
import shutil
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEV = os.path.join(ROOT, 'tools', 'pcsx2_dev')
LOG = os.path.join(DEV, 'access', 'access.log')
os.environ.setdefault('THIRDAGE_ACCESS_DEVPORT', '27152')
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import tdev  # noqa: E402


def ask(cmd):
    try:
        return tdev.ask(cmd)
    except Exception as e:  # the dev server is busy during a reload
        return 'error ' + str(e)


def main():
    slot = int(sys.argv[1])
    limit = float(sys.argv[2]) if len(sys.argv) > 2 and not sys.argv[2].startswith('--') else 240
    if '--file' in sys.argv:
        src = sys.argv[sys.argv.index('--file') + 1]
        dst = [f for f in os.listdir(os.path.join(DEV, 'sstates')) if f.startswith('SLUS-21027') and f.endswith('.01.p2s')]
        stem = dst[0][:-len('.01.p2s')]
        shutil.copy2(src, os.path.join(DEV, 'sstates', f'{stem}.40.p2s'))
        slot = 40
    start_size = os.path.getsize(LOG)
    subprocess.run([sys.executable, '-I', os.path.join(ROOT, 'tools', 'dev.py'), 'load', str(slot)], check=True)
    time.sleep(3)
    ask('kill 1'), ask('god 1')
    t0 = time.time()
    ask('key goal')
    end = None
    while time.time() - t0 < limit and not end:
        time.sleep(2)
        mode = ask('mode').strip()
        if mode in ('menu', 'battle', 'message', 'other'):
            ask('pad CROSS 6')
        elif mode == 'film':
            ask('pad START 6')
        with open(LOG, encoding='utf-8', errors='replace') as f:
            f.seek(start_size)
            text = f.read()
        for line in text.splitlines():
            if 'WALK end:' in line and ('Пришли' in line or 'Не могу' in line or 'Застрял' in line or
                                        'Дальше дороги' in line or 'Дороги' in line or 'остановлена' in line):
                end = line
    with open(LOG, encoding='utf-8', errors='replace') as f:
        f.seek(start_size)
        text = f.read()
    lines = text.splitlines()
    spoken = [l.split('text=', 1)[1] for l in lines if 'SPEAK' in l and 'text=' in l]
    blocked = sum('WALK blocked' in l for l in lines)
    swings = sum('camera corrected' in l for l in lines)
    print(f'{time.time() - t0:.0f} s, blocked {blocked}, camera corrections {swings}')
    print('end:', end or 'NOT ENDED')
    for s in spoken[-12:]:
        print('  say:', s[:160])


if __name__ == '__main__':
    main()
