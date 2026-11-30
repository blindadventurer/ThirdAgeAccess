"""storywalk.py: on the TEST copy, autowalk to quest markers one after another, as a player would press End.

  python -I tools\\storywalk.py NAME_PART [NAME_PART ...] [--minutes M]
For each name: select it in the quest-marker category (PageDown until the spoken entry contains it), press End, then
follow the walk: battles and messages get Cross, films Start; the mod resumes the walk by itself after a battle.
Ends a target on "Пришли", a failure line, or M minutes (default 6). Log: research\\port\\storywalk.log.
"""
import os
import sys
import time

os.environ.setdefault('THIRDAGE_ACCESS_DEVPORT', '27151')
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from tdev import ask  # noqa: E402

ENDS = ('Пришли', 'Застрял', 'Не могу', 'Слишком долго', 'Цель пропала', 'Дальше дороги', 'Дороги к цели',
        'Сначала выберите', 'Сейчас недоступно')
LOG = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'research', 'port', 'storywalk.log')


def speech():
    lines = [l for l in ask('log 60').split('\n') if 'SPEAK' in l]
    return lines[-1].split('text=', 1)[-1] if lines else ''


def pos():
    return ' '.join(ask('state').split()[9:12])


def main():
    sys.stdout.reconfigure(encoding='utf-8')
    args = sys.argv[1:]
    minutes = 6.0
    if '--minutes' in args:
        i = args.index('--minutes')
        minutes = float(args[i + 1])
        del args[i:i + 2]
    out = open(LOG, 'a', encoding='utf-8')

    def log(s):
        line = time.strftime('%H:%M:%S ') + s
        print(line, flush=True)
        out.write(line + '\n')
        out.flush()

    def settle(limit=60):
        for k in range(limit):
            m = ask('mode').strip()
            if m == 'explore':
                return True
            if m == 'menu' and k % 3 == 2:
                ask('pad TRIANGLE 4')
            else:
                ask('pad START 6' if (m == 'film' and k % 3 == 2) else 'pad CROSS 8')
            time.sleep(1.0)
        return False

    def follow(minutes):
        t0 = time.time()
        menu_n = [0]
        while time.time() - t0 < minutes * 60:
            time.sleep(2.0)
            s = speech()
            if s.startswith(ENDS):
                return s
            m = ask('mode').strip()
            if m == 'menu':
                # results screens want Cross (their arena is not always far below: West Moria's is at y -2); a Start
                # menu opened by mistake wants Triangle: Cross twice, then Triangle
                menu_n[0] += 1
                ask('pad TRIANGLE 4' if menu_n[0] % 3 == 0 else 'pad CROSS 8')
            elif m in ('battle', 'message'):
                ask('pad CROSS 8')
            elif m == 'other':  # a movie (the Epic Scenes play in state 4) or a load: Start and Cross by turns
                menu_n[0] += 1
                ask('pad START 6' if menu_n[0] % 2 else 'pad CROSS 8')
            elif m == 'film':
                # results screens can be state 5 too (hero in the arena, far below): Cross; else Start and Cross
                # by turns (Start skips a film, Cross a prompt)
                y = float(ask('state').split()[10])
                k = int(time.time() / 1.5) % 2
                ask('pad CROSS 8' if (y < -300 or k) else 'pad START 6')
        ask('key walk')
        return 'timeout'

    log('---- storywalk %s' % ' | '.join(args))
    for want in args:
        settle()
        if '_' in want:  # a trigger or object of the level by name (dev walktrig): Trig_..., IGC07_Trigger, gamesave04
            log('target %s from %s: %s -> %s' % (want, pos(), ask('walktrig ' + want).strip(), (time.sleep(0.5), speech())[1]))
            t0 = time.time()
            result = follow(minutes)
            if result.startswith('Пришли') and any(k in want for k in ('Rune', 'Chest', 'Door', 'gamesave')):
                ask('pad CROSS 8')  # open the chest / use the door or save point, as the player would
                time.sleep(2.5)
                result += ' + Cross: ' + speech()
            log('  result after %.0f s: %s (hero at %s, mode %s)' % (time.time() - t0, result, pos(), ask('mode').strip()))
            continue
        ask('key cat_next')  # rebuild the list from here, then step to the quest-marker category
        ask('key cat_prev')
        for _ in range(5):
            if speech().startswith('Задания'):
                break
            ask('key cat_next')
        found = False
        for _ in range(12):
            ask('key next')
            if want.lower() in speech().lower():
                found = True
                break
        if not found:
            log('target %s: not in the list (%s)' % (want, speech()))
            continue
        target = speech()
        ask('key walk')
        time.sleep(0.5)
        log('target %s from %s: %s -> %s' % (want, pos(), target, speech()))
        t0 = time.time()
        result = follow(minutes)
        log('  result after %.0f s: %s (hero at %s, mode %s)' % (time.time() - t0, result, pos(), ask('mode').strip()))


main()
