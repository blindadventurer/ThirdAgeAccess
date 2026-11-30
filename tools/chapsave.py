"""chapsave.py: a memory-card save at the start of a chapter, made in the PORT test copy (game_test) for the PCSX2 copies.

  python -I tools\\chapsave.py MAP SLOT      e.g.  chapsave.py e03c01 3   (Osgiliath into card slot 3)

Starts game_test from research\\port\\states\\forest_14900.state with --warp MAP@15000 and the card folder
research\\port\\cards_saves, skips the films, finds the save point nearest the hero (dev "scan", names with
"gamesave"), teleports 4 m from it, walks into it (a trigger fires only on entering), answers "Do you want to save
your game?" with Yes, moves to SLOT and saves. The save folders then go into a PCSX2 card with mymcplus
(C:\\tools\\mymcplus). Proven 2026-11-30: a port save loads in PCSX2 (US disc) at the very spot it was made.
Party levels are the forest's (the warp keeps them): fights there need the dev god / kill commands.
"""
import math
import os
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GAME = r'C:\Games\TheThirdAge\TLOTR_TTA_Recomp_Bozo\game_test'
LOG = os.path.join(GAME, 'access', 'access.log')
os.environ['THIRDAGE_ACCESS_DEVPORT'] = '27151'
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import tdev  # noqa: E402


def ask(c):
    try:
        return tdev.ask(c)
    except OSError:
        return ''


def last_speech(n=1):
    lines = [l for l in open(LOG, encoding='utf-8', errors='replace') if 'SPEAK' in l or 'MESSAGE ' in l]
    return ' | '.join(l.split('text=')[-1].strip() for l in lines[-n:])


def press(b, wait=3.0):
    ask('pad %s 8' % b)
    time.sleep(wait)
    print('  %s -> %s: %s' % (b, ask('mode').strip(), last_speech()))


def main():
    mapname, slot = sys.argv[1], int(sys.argv[2])
    subprocess.run(['powershell', '-NoProfile', '-Command',
                    "Get-Process tta -ErrorAction SilentlyContinue | Where-Object { $_.Path -like '*game_test*' } | "
                    "Stop-Process -Force"], capture_output=True)
    time.sleep(2)
    env = dict(os.environ, THIRDAGE_ACCESS_SILENT='1', TTA_CHEATS='hp,ap,kill')
    subprocess.Popen([os.path.join(GAME, 'tta.exe'), '--elf', 'SLUS_210.27', '--iso', 'disc.iso', '--pad-script',
                      r'..\source\tools\pads\pad_none.txt', '--frames', '0', '--load-state',
                      os.path.join(ROOT, 'research', 'port', 'states', 'forest_14900.state'), '--warp', mapname + '@15000',
                      '--card-dir', os.path.join(ROOT, 'research', 'port', 'cards_saves')], cwd=GAME, env=env,
                     stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    t0 = time.time()
    while time.time() - t0 < 300:
        time.sleep(4)
        m = ask('mode').strip()
        st = ask('state')
        if m == 'film':
            ask('pad START 6')
        elif m in ('message', 'other') and 'frame' in st and int(st.split()[1]) > 15300:
            ask('pad CROSS 6')
        elif m == 'explore' and 'frame' in st and int(st.split()[1]) > 15300:
            break
    print('free walking:', ask('state').strip()[:100])
    hero = [float(x) for x in ask('state').split('pos')[1].split()[:3]]
    best = None
    for line in ask('scan').splitlines():
        if 'gamesave' not in line.lower() and 'savepoint' not in line.lower():
            continue
        p = [float(x) for x in line.split('pos')[1].split()[:3]]
        if abs(p[0]) < 0.01 and abs(p[2]) < 0.01:
            continue  # parked spares at the origin (gamesave_extra_01)
        d = math.dist(p, hero)
        if not best or d < best[0]:
            best = (d, p, line.split()[-1])
    if not best:
        print('no save point in the scan')
        return
    d, p, name = best
    print('nearest save point %s at %s, %.0f m' % (name, p, d))
    # 4 m off along the line from the hero, then walk in (teleporting into a trigger does not fire it)
    dx, dz = hero[0] - p[0], hero[2] - p[2]
    n = math.hypot(dx, dz) or 1.0
    ox, oz = p[0] + dx / n * 4, p[2] + dz / n * 4
    print(ask('tp %.2f %.2f %.2f' % (ox, p[1] + 0.5, oz)).strip())
    time.sleep(2)
    ask('head %.1f 150' % math.degrees(math.atan2(p[0] - ox, p[2] - oz)))
    time.sleep(3)
    press('CROSS')
    if 'save your game' not in last_speech(4):
        print('no save prompt; stopping here')
        return
    press('CROSS')
    for _ in range(slot - 1):
        press('DOWN', 1.5)
    press('CROSS', 4)
    if 'overwrite' in last_speech(3).lower():
        press('LEFT', 1.5)
        press('CROSS', 4)
    print('card folders:', os.listdir(os.path.join(ROOT, 'research', 'port', 'cards_saves', 'mc0')))


if __name__ == '__main__':
    main()
