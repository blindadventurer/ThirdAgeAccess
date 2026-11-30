r"""goalwalk.py: on the TEST copy, follow the game's own current goals (the minimap's orange dots: pool objects with
flag 0x80000 at +0x98) one after another with the mod's walker, as a player pressing End would.

  python -I tools\goalwalk.py [MINUTES_TOTAL] [MINUTES_EACH]
Each round: read the goals (dumpram), walk to the nearest (dev walktrig), handle battles / messages / films / results
screens on the way, press Cross on arrival (chests, doors, save points), and log story events (quests completed,
level changes). A goal that stays unreached twice is reached by teleport (Ctrl+End, the mod's own fallback) and
logged as such. Log: research\port\goalwalk.log.
"""
import os
import struct
import sys
import tempfile
import time

os.environ.setdefault('THIRDAGE_ACCESS_DEVPORT', '27151')
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from tdev import ask as _ask  # noqa: E402


def ask(command):
    """The dev server, again for half a minute when it is away (the mod reloads: 07:21 the bot died on a reset)."""
    for _ in range(15):
        try:
            return _ask(command)
        except OSError:
            time.sleep(2)
    return _ask(command)

ENDS = ('Пришли', 'Застрял', 'Не могу', 'Слишком долго', 'Цель пропала', 'Дальше дороги', 'Дороги к цели',
        'Сначала выберите', 'Сейчас недоступно', 'Почти пришли', 'Мод перезагружен')
LOG = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'research', 'port', 'goalwalk.log')
# one dump per game: the port's and PCSX2's bots shared one file and read each other's goals (10:44)
DUMP = os.path.join(tempfile.gettempdir(), 'tta_goalwalk_%s.bin' % os.environ.get('THIRDAGE_ACCESS_DEVPORT', '27151'))


def goals():
    ask('dumpram ' + DUMP)
    r = open(DUMP, 'rb').read()
    u = lambda a: struct.unpack_from('<I', r, a & 0x1ffffff)[0]
    f = lambda a: struct.unpack_from('<f', r, a & 0x1ffffff)[0]
    tab = u(0x3dff84) & 0x1ffffff
    names = {}
    for k in range(u(tab + 12)):
        i, raw = struct.unpack_from('<I28s', r, tab + 16 + k * 32)
        names[i] = raw.split(b'\0')[0].decode('latin-1')
    out, n, seen = [], u(0x3bad18), 0
    global MARKERS
    MARKERS = []
    while n and seen < 2000:
        seen += 1
        nm = names.get(u(n + 0x84), '?')
        if u(n + 0x98) & 0x80000:
            out.append((nm, f(n + 0x50), f(n + 0x54), f(n + 0x58)))
        # quest markers; switches open gates; Quest_* / PIW_* objects start talks (Helm's Deep, 10:30); not the
        # ones parked at the origin
        elif ((nm.startswith(('MapBlink_', 'Quest_', 'PIW_')) or any(w in nm for w in ('inch', 'Switch', 'Lever', 'Encounter', '_Enc')))
              and (abs(f(n + 0x50)) > 0.5 or abs(f(n + 0x58)) > 0.5)):
            MARKERS.append((nm, f(n + 0x50), f(n + 0x54), f(n + 0x58)))
        n = u(n + 0x70)
    # the pool's other chain (+0) holds more places (Osgiliath's wave01_* fight places, 11:51), as the scanner reads
    have = {m[0] for m in MARKERS}
    n, seen = u(0x3bad18), 0
    while n and seen < 3000:
        seen += 1
        nm = names.get(u(n + 0x84), '?')
        if nm not in have and (nm.startswith(('MapBlink_', 'Quest_', 'PIW_')) or
                               any(w in nm for w in ('inch', 'Switch', 'Lever', 'Encounter', '_Enc')))                 and (abs(f(n + 0x50)) > 0.5 or abs(f(n + 0x58)) > 0.5):
            MARKERS.append((nm, f(n + 0x50), f(n + 0x54), f(n + 0x58)))
            have.add(nm)
        n = u(n)
    return out, names.get(u(tab + 16), '?'), u(tab + 12)


# PCSX2 only (GOALWALK_PINE=slot number of its PINE server): a savestate in slot 2 every 8 minutes of free walking,
# loaded again when the game stays out of free walking for 6 minutes (a fight froze for good at 08:32 and the run
# would have started over from the forest)
PINE = int(os.environ.get('GOALWALK_PINE', '0'))


def pine_call(what):
    if not PINE:
        return False
    sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'companion'))
    import pine  # noqa: E402
    try:
        pn = pine.Pine(PINE)
        (pn.save_state if what == 'save' else pn.load_state)(2)
        pn.close()
        return True
    except Exception:  # noqa: BLE001
        return False


MARKERS = []  # quest place markers without the goal flag (PCSX2 07:30: open quests, no flagged goal)


STORY = ('Teleport', 'Door', 'Quest', 'Trigger', 'Riders', 'Travel', 'Warp', 'PIW', 'Encounter', 'EncTrig', 'Morwain',
         'Camp', 'Warg', 'Wild', 'WarBand', 'Altar', 'Trapped', 'Exit', 'Theoden', 'Legolas', 'Aragorn', 'Gimli',
         'Gamling', 'Gandalf', 'Faramir', 'Eowyn')  # talks: Trig_Gamling_e2c5v8 (Helm's Deep, 10:45)
FIGHTS = ('Encounter', 'EncTrig', 'Quest',  # EncTrigTest_balrog starts the Balrog (East Moria script 252, 21:45)
           'Riders', 'Camp', 'Warg', 'Wild', 'WarBand', 'Altar', 'Trapped', 'Exit', 'Travel',
          'IGC', 'Theoden', 'Legolas', 'Aragorn', 'Gimli', 'Gamling', 'Gandalf', 'Faramir', 'Eowyn')  # films (IGC07_Trigger etc.) move the story on (chapter 1, 2026-11-28)  # open side quests are fights
NOT_STORY = ('Trig_Zone', 'Cam', 'Prime', 'igc', 'preload', 'VFX', 'Bank', 'AT_', 'Turnback', 'EndLevel', 'Preload', 'Random', 'Chest',
             'Audio', 'Sound', 'Light', 'Death', 'Kill', 'Fall')  # Trigger_Death: a fall to death (09:15)


def quest_words():
    """Words of the started quests' names, from the last dump: the quest table *(0x3d48c8) (0x50-byte records, code
    as text at +0, index +4, count 0x3d48c4), state byte 0x3a6ce6 + index (1 = started), the name after its key
    "qst_<code>_nm" in the string table (NOTEBOOK "Quest states PROVEN"). A player reads them in the quest journal;
    the bot weighs story triggers by them (Rohan: "Riders in the village" -> Trigger_Riders_Village, 2026-11-30)."""
    import re
    import struct
    try:
        ram = open(DUMP, 'rb').read()
    except OSError:
        return set()
    u32 = lambda a: struct.unpack_from('<I', ram, a & 0x1ffffff)[0]
    words = set()
    try:
        count, table = u32(0x3d48c4), u32(0x3d48c8)
        for i in range(min(count, 200)):
            rec = table + i * 0x50
            code = ram[(rec & 0x1ffffff):(rec & 0x1ffffff) + 4].split(b'\0')[0].decode('latin-1')
            idx = u32(rec + 4) & 0xffff
            if ram[0x3a6ce6 + idx] != 1:
                continue
            key = ('qst_%s_nm' % code.lower()).encode() + b'\0'
            at = ram.find(key)
            while at >= 0:
                end = ram.find(b'\0', at + len(key))
                text = ram[at + len(key):end].decode('latin-1', 'replace')
                if text and not re.fullmatch(r'[a-z0-9_]+', text):
                    for w in re.findall(r'[A-Za-z]{4,}', text):
                        if w.lower() not in ('side', 'near', 'find', 'kill', 'save', 'with', 'from', 'into', 'edge'):
                            words.add(w.lower())
                    break
                at = ram.find(key, at + 1)
    except (struct.error, IndexError):
        pass
    return words


def trigger_positions():
    """name -> (x, y, z) of every trigger handle in the last dump (tools\triggers.py)."""
    import subprocess
    listing = subprocess.run([sys.executable, '-I', os.path.join(os.path.dirname(os.path.abspath(__file__)),
                                                                   'triggers.py'), DUMP],
                             capture_output=True, text=True, encoding='utf-8', errors='replace').stdout
    out = {}
    for line in listing.splitlines():
        p = line.split()
        try:
            out.setdefault(p[0], (float(p[1]), float(p[2]), float(p[3])))
        except (ValueError, IndexError):
            pass
    return out


def story_triggers(hx, hz, tried):
    """The level's story triggers (doors, zone links, quest and rider triggers) not tried yet, nearest first."""
    out = []
    # every trigger handle of the level (tools\triggers.py over the last dump): the dev "triggers" list holds only
    # zone-like ones, without Trig_WargCamp* and the other fight triggers (PCSX2 08:20)
    import subprocess
    listing = subprocess.run([sys.executable, '-I', os.path.join(os.path.dirname(os.path.abspath(__file__)),
                                                                   'triggers.py'), DUMP],
                             capture_output=True, text=True, encoding='utf-8', errors='replace').stdout
    qwords = quest_words()
    for line in listing.splitlines():
        p = line.split()
        if len(p) < 4 or p[0] in tried:
            continue
        # a one-shot trigger that has fired is done (its flags bit 0; triggers.py says "fired"): the bot went back
        # 350 m to the East Moria start for IGC1A_Trigger, a film long played (21:37)
        if line.rstrip().endswith(' fired'):
            continue
        # triggers that fire every time (flags bit 2) are zones, cameras, sounds, film helpers: not story steps,
        # except the zone links (East Moria's IGC1A_Trigger copy 45 m down in the chasm, 21:44)
        if line.rstrip().endswith(' repeat') and not any(w in p[0] for w in ('Teleport', 'Travel', 'Door', 'Exit', 'Warp')):
            continue
        if not any(w in p[0] for w in STORY) or any(w in p[0] for w in NOT_STORY):
            continue
        try:
            x, y, z = float(p[1]), float(p[2]), float(p[3])
        except ValueError:
            continue
        # unplaced logic triggers: y exactly 0, nan or absurd numbers (Helm's Deep Quest_* at (128, 0, 0), 11:00)
        if y == 0.0 or not all(abs(v) < 5000 for v in (x, y, z)):
            continue
        # fights and quest triggers first (side quests such as "Hunt all Warg Packs" are fights; PCSX2 08:00)
        d2 = (x - hx) ** 2 + (z - hz) ** 2
        # fights near by first (old far rider triggers sent the hero 800 m back east, 09:07)
        first = 0 if any(w in p[0] for w in FIGHTS) and d2 < 150 ** 2 else 1
        # the started quests' words first (a story step of the current quest), then fights near by, then distance
        score = -sum(1 for w in qwords if w in p[0].lower())
        out.append((score, first, d2, p[0]))
    # quest place markers (no goal flag) count as ordinary story places, by distance
    for m in MARKERS:
        if m[0] not in tried and abs(m[2]) < 5000 and m[2] > -90:  # not the parked ones (y -100)
            d2 = (m[1] - hx) ** 2 + (m[3] - hz) ** 2
            # fight places (Osgiliath's defenders: wave01_*, *_Encounter_Template, Beach_Enc01) as fights
            fight = any(w in m[0] for w in ('Encounter', '_Enc')) and d2 < 150 ** 2
            out.append((-sum(1 for w in qwords if w in m[0].lower()), 0 if fight else 1, d2, m[0]))
    return [t[-1] for t in sorted(out)]


def mem32(addr):
    try:
        return int(ask('r32 0x%x 1' % addr).split()[-1], 16)
    except (ValueError, IndexError):
        return 0


def spend_points(log):
    """Levels give points to spend on the Stats screen (Start menu, first command); the game raises nothing by itself
    (the player, 16:30: the bot's party fought at level 19 with the starting stats). Every party member: Dexterity
    (to hit), Spirit, Strength, 20 presses each (extra presses do nothing), Cross, Cross (Commit Changes? Yes), R1."""
    def press(b, n=1, wait=0.3):
        for _ in range(n):
            ask('pad %s 4' % b)
            time.sleep(wait)
    try:
        party = int(ask('state').split()[5])
    except (ValueError, IndexError):
        return
    press('START', 1, 1.5)
    press('CROSS', 1, 1.5)
    if not any('iStat.UpdateAbilityItem' in l or 'iNavm' in l and 'Stats' in l for l in ask('log 30').splitlines()):
        press('START', 1, 1.0)
        log('   stats: the Stats screen did not open')
        return
    for _ in range(min(party, 6)):
        row = 0
        press('UP', 6)
        for target in (4, 1, 0):
            press('DOWN' if target > row else 'UP', abs(target - row))
            row = target
            press('RIGHT', 20, 0.22)
        press('CROSS', 1, 0.8)
        press('CROSS', 1, 0.8)
        press('R1', 1, 0.8)
    press('START', 1, 1.0)
    log('   stats: points spent for %d characters' % party)


def end_long_fight(log):
    """A fight that has lasted 5 minutes: the enemies' health to 0 (battle participants 0x3a5580, actor +8, enemy type
    0x0D at +0x88, health +0x9C). A 25-minute Minas Tirith fight (two Morgul enemies held at 1 and never hit) ended at
    once with its rewards and the story went on (17:19)."""
    n = 0
    for i in range(16):
        a = mem32(0x3a5580 + i * 0x18 + 8)
        if 0x100000 <= a < 0x2000000 and mem32(a + 0x88) == 0x0d and 0 < mem32(a + 0x9c) < 1000000:
            ask('w32 %x 0' % (a + 0x9c))
            n += 1
    if n:
        log('   battle: 5 minutes long, %d enemies set to 0 health' % n)


def speech():
    lines = [l for l in ask('log 60').split('\n') if 'SPEAK' in l]
    return lines[-1].split('text=', 1)[-1] if lines else ''


def hero():
    p = ask('state').split()
    return float(p[9]), float(p[10]), float(p[11])


def main():
    sys.stdout.reconfigure(encoding='utf-8')
    total = float(sys.argv[1]) if len(sys.argv) > 1 else 60
    each = float(sys.argv[2]) if len(sys.argv) > 2 else 8
    out = open(LOG, 'a', encoding='utf-8')

    def log(s):
        line = time.strftime('%H:%M:%S ') + s
        print(line, flush=True)
        out.write(line + '\n')
        out.flush()

    battle_bad = set()  # action-list entries whose skill list had nothing usable (this fight)
    disagree = {'n': 0}

    fight = {'since': None}

    def unstick(k):
        if os.environ.get('GOALWALK_GOD') == '1':
            ask('god 1')  # again after a hot reload of the mod
            ask('kill 1')  # enemies at 1 health: fights end fast (15:45)
        if os.environ.get('GOALWALK_CALM', '1') == '1':
            ask('calm 1')
        m = ask('mode').strip()
        if m == 'explore':
            battle_bad.clear()
            fight['since'] = None
            return True
        if mem32(0x3b1064 - 0x0c) == 1 or hero()[1] < -150:
            if fight['since'] is None:
                fight['since'] = time.time()
            elif time.time() - fight['since'] > 300:
                end_long_fight(log)
                fight['since'] = time.time()
        sp = speech()
        if m != 'explore' and mem32(0x3b29a0 + 0x24) != 0:
            # the Start menu (any tab, Scenes too) before the battle rule: the battle flags stay up after a fight and
            # the bot kept "fighting" inside the Scenes tab (Minas Tirith 15:20-15:36). Start / Triangle close it.
            ask(('pad START 6', 'pad TRIANGLE 6')[k % 2])
            return False
        if m == 'message' and sp.strip() in ('Yes', 'No') and mem32(0x3b4c88 - 0x0c) == 1:
            ask('pad DOWN 6')  # a yes/no pop-up after a fight ("View it now?"): No
            time.sleep(0.4)
            ask('pad CROSS 8')
            return False
        # the Watcher fight read state 5 ("film"): Start and Cross by turns led into a skill list and the game froze
        # (10:48); on the battle arena (far below the level) the battle rule holds whatever the mode
        if m in ('menu', 'film', 'other', 'battle') and (hero()[1] < -300 or mem32(0x3b1064 - 0x0c) == 1
                                                         or mem32(0x3b1138 - 0x0c) == 1):
            # the action menus shown: a fight, even while the hero still reads his old place (the Watcher fight
            # opened in state 5 at the gate's position and Cross went into Sword Craft, 13:56)
            m = 'battle_menu'
        if m == 'battle_menu':
            # Action list (Menu0 0x3b1064) and skill list (Menu1 0x3b1138): entries of 0x28 bytes from the array at
            # P+0x8C, +0x20 = 1 when greyed (the Watcher fight greys Attack and the sword skills: Cross on a greyed
            # skill froze the fight, 10:47 / 10:52 / 13:56). Go to the first usable entry and take it; a skill list
            # with nothing usable goes back and that action is not tried again in this fight.
            def usable(p):
                arr, out = mem32(p + 0x8c), []
                # the skill list's count is the word before it (Leadership: 1); stale entries of an earlier list
                # follow it (Hadhod's Call Fire Spirits after Company Might: the bot pressed Right for ever, 14:33)
                n = mem32(p - 4) if p == 0x3b1138 else 8
                for i in range(min(n, 8)):
                    e = arr + i * 0x28
                    if not (0x100000 <= arr < 0x2000000) or not (0x100000 <= mem32(e + 4) < 0x2000000):
                        break
                    out.append(mem32(e + 0x20) == 0)  # +0x20 = 1: greyed (Attack and Fluid Strike vs the Watcher)
                return out

            def entry_code(p, i):  # an action's code word ('ESld', 'GSwd'...): per character and action
                return mem32(mem32(p + 0x8c) + i * 0x28).to_bytes(4, 'little').decode('latin-1').lower()

            def go(p, want, cols=1):
                # the skill list is two columns (Gift of Elrond | Loudwater Fury, 14:04): Right/Left, then Down/Up
                cur = mem32(p + 0x18)
                if cur == want:
                    ask('pad CROSS 8')
                elif cur % cols != want % cols:
                    ask('pad RIGHT 6' if cur % cols < want % cols else 'pad LEFT 6')
                else:
                    ask('pad DOWN 6' if cur < want else 'pad UP 6')

            # which list has the focus: both keep their shown flag (P-0x0C = 1) while the turn goes back to the action
            # list (14:06), so the last action/skill list line of the mod's log decides
            # ...and the log raced a new turn (14:15: Cross went into Berethor's Sword Craft). The word 0x14 before
            # the action list reads 1 while its skill list is open, 0 while the action list has the focus.
            in_skills = mem32(0x3b1064 - 0x14) == 1
            # that word lags the screen (14:29: Cross by the action-list rule landed in Company Might): when it and
            # the log's last list line disagree, press nothing this time
            am = [l for l in ask('log 80').splitlines() if 'iAMenu.UpdateMenu' in l]
            log_skills = bool(am) and 'UpdateMenu1Item' in am[-1]
            # ...but not for ever: a new turn on the remembered action logs nothing; after 3 ticks memory wins
            if in_skills != log_skills and disagree['n'] < 3:
                disagree['n'] += 1
                return False
            disagree['n'] = 0
            if in_skills and not (0x100000 <= mem32(0x3b1138 + 0x8c) < 0x2000000):
                # the skill list's array is gone: target choice, the fight's end or the results screen (the flags stay
                # up after a fight; Circle there looped on "Experience Earned", 14:59): Cross
                ask('pad CROSS 8')
                return False
            if in_skills and mem32(0x3b1138 - 0x0c) == 1:
                ok = usable(0x3b1138)
                if True in ok:
                    # an attacking skill first (hint "...attack..."); the 14:19 "freeze" on Company Might was the bot
                    # pressing Right for ever toward a stale entry, not the buff
                    arr = mem32(0x3b1138 + 0x8c)
                    want = ok.index(True)  # else the first usable (a buff helps too: Company Might worked, 14:10)
                    for i, u in enumerate(ok):
                        h = ask('str 0x%x' % mem32(arr + i * 0x28 + 0x0c)).strip().lower() if u else ''
                        # "Call a Water Spirit to attack." / "Powerful melee attack." yes; "Increases all attack
                        # damage of the party." no
                        if u and ('to attack' in h or h.endswith('attack.')) and 'party' not in h:
                            want = i
                            break
                    if want >= 0:
                        go(0x3b1138, want, 2)
                    else:
                        battle_bad.add(entry_code(0x3b1064, mem32(0x3b1064 + 0x18)))
                        log('   battle: no attacking skill in this list, back (Circle)')
                        ask('pad CIRCLE 6')  # Circle backs out of a battle list; Triangle did nothing (14:35)
                else:
                    battle_bad.add(entry_code(0x3b1064, mem32(0x3b1064 + 0x18)))
                    log('   battle: nothing usable in this list, back (Circle)')
                    ask('pad CIRCLE 6')
            elif mem32(0x3b1064 - 0x0c) == 1:
                ok = usable(0x3b1064)
                # entering a skill list whose skills are all greyed froze the game for good (14:00: no button left
                # Fluid Strike). When Attack (code 'Aswd') is greyed, the crafts of the same weapon ('ESwd') are too:
                # skip them. Codes are the entries' first word (ASCII, little-endian).
                arr = mem32(0x3b1064 + 0x8c)
                code = [mem32(arr + i * 0x28).to_bytes(4, 'little').decode('latin-1').lower() for i in range(len(ok))]
                if ok and not ok[0]:
                    for i in range(1, len(ok)):
                        if code[i][1:] == code[0][1:]:
                            ok[i] = False
                cands = [i for i, u in enumerate(ok) if u and code[i] not in battle_bad]
                go(0x3b1064, cands[0] if cands else 0)
            else:
                ask('pad CROSS 8')  # targets, turn order: Cross
            return False
        if m == 'menu':
            # PCSX2's real battles read state 6 with the walking flag 0 ("menu"): Triangle there backs out of the
            # action list and the fight never ends (07:28). The battle action / turn menus or the arena far below
            # the level (y about -620) mean a fight: Cross attacks.
            menus = [l for l in ask('log 40').splitlines() if ' MENU ' in l]
            if (menus and ('iAMenu' in menus[-1] or 'iCStatus' in menus[-1])) or hero()[1] < -300:
                # always the plain Attack (first item of the action list): a skill list (Menu1) goes back, any other
                # action moves up to Attack; Cross on a greyed skill (Guardian Strike) held a fight 9 minutes (08:41)
                # read from the menu objects, not the log: the log only shows a change of the selection, so an action
                # list opening on Sword Craft (remembered) logged nothing and Cross went into the skills (the Watcher
                # froze twice, 10:47 and 10:52). iAMenu Menu0 0x3b1064 / Menu1 0x3b1138: list array +0x24 while
                # shown? no: that is 0 for these menus), selected index +0x18 (NOTEBOOK menu objects).
                # shown flag: the word 0x0C before the object is 1 (menus.cpp's own test)
                menu1 = mem32(0x3b1138 - 0x0c) == 1
                menu0, index0 = mem32(0x3b1064 - 0x0c) == 1, mem32(0x3b1064 + 0x18)
                if menu1:
                    ask('pad TRIANGLE 6')
                elif menu0 and index0 != 0:
                    ask('pad UP 6')
                else:
                    ask('pad CROSS 8')
                return False
        if sp in ('Travel', 'Travel Menu', 'Resume Game'):  # the save point's menu: Resume Game (first item)
            ask('pad UP 6' if sp == 'Travel' else 'pad CROSS 8')
            return False
        if m == 'message' and ('save' in sp.lower() or 'overwrite' in sp.lower()):
            ask('pad DOWN 6')  # "Do you want to save your game?": No (the test copy's cards live in memory anyway)
            time.sleep(0.4)
            ask('pad CROSS 8')
            return False
        if m == 'message' and 'View it now' in sp:
            ask('pad DOWN 6')  # "You received an Epic Scene... View it now?": No (Yes opens the Scenes viewer,
            time.sleep(0.4)   # where every further Cross replays a movie: an hour lost, 02:39)
            ask('pad CROSS 8')
        elif m in ('battle', 'message'):
            ask('pad CROSS 8')
        elif m == 'menu' and ask('r32 0x3b29c4 1').split()[-1] != '00000000':
            # the Start menu (iMain list built): Start / Triangle only; Cross in its Scenes tab replays movies (13:40)
            ask(('pad START 6', 'pad TRIANGLE 6')[k % 2])
        elif m == 'menu':  # a Start/Scenes menu closes with Triangle; results screens need Cross
            # the Start menu closes with START in PCSX2 (Triangle left it open, 11:25); results need Cross
            ask(('pad TRIANGLE 6', 'pad START 6', 'pad CROSS 8')[k % 3])
        elif m == 'other' and any(w in l for l in ask('log 20').splitlines() for w in ('iNavm', 'iMain')):
            # the port's Start menu reads state 2 ("other"; Minas Tirith 12:56): Start closes it, Cross went into Stats
            ask(('pad START 6', 'pad TRIANGLE 6')[k % 2])
        else:  # film / other / results in state 5: Start and Cross by turns
            ask('pad START 6' if k % 2 else 'pad CROSS 8')
        return False

    t_all = time.time()
    fails = {}
    # goals and triggers given up on survive a restart of the bot (each restart sent it 10 minutes back to Rohan's
    # gate winches, 23:30)
    wait_file = os.path.join(os.path.dirname(LOG), 'goalwalk_wait_%s.json' % os.environ.get('THIRDAGE_ACCESS_DEVPORT'))
    try:
        import json
        saved = json.load(open(wait_file, encoding='utf-8'))
    except (OSError, ValueError):
        saved = {}

    def save_waits():
        import json
        try:
            json.dump({'story': story_wait, 'skipped': skipped, 'skip_n': skip_n}, open(wait_file, 'w', encoding='utf-8'))
        except OSError:
            pass
    skipped = {}
    last_pos = [None, None]
    skipped.update(saved.get('skipped', {}))
    skip_n = dict(saved.get('skip_n', {}))  # times each goal was given up on: the wait grows 15, 30, 60 .. 240 minutes (Rohan's gate winches
    # came back every 15 minutes and pulled the bot off the riders, 22:50)

    def skip(nm):
        skipped[nm] = time.time()
        skip_n[nm] = skip_n.get(nm, 0) + 1
        save_waits()

    def waiting(nm):
        return time.time() - skipped.get(nm, 0) < 900 * min(16, 2 ** max(0, skip_n.get(nm, 1) - 1))
    arrived = {}
    # places already tried stay tried across restarts (per dev port: one file for the port, one for PCSX2)
    tried_file = os.path.join(os.path.dirname(LOG), 'goalwalk_tried_%s.txt' % os.environ.get('THIRDAGE_ACCESS_DEVPORT'))
    try:
        tried = set(open(tried_file, encoding='utf-8').read().split())
    except OSError:
        tried = set()
    idle_since = None
    story_wait = dict(saved.get('story', {}))
    still = {'pos': None, 'n': 0}

    def same_place_check():
        # Two walk results in a row at the same spot: a screen the mod reads as free walking holds the game (the
        # "Experience Earned" results in state 5 with the walking flag 1: the hero never moved, 08:58-09:06). Cross
        # closes it; in free walking Cross only talks or opens.
        p = hero()
        # not in a fight (the arena far below, or the action lists up): Cross there can take a greyed skill (14:44)
        if p[1] < -150 or mem32(0x3b1064 - 0x0c) == 1 and ask('mode').strip() != 'explore':
            still['pos'], still['n'] = None, 0
            return
        if still['pos'] and abs(p[0] - still['pos'][0]) < 0.5 and abs(p[2] - still['pos'][2]) < 0.5:
            still['n'] += 1
        else:
            still['pos'], still['n'] = p, 0
        if still['n'] >= 1:
            log('   no move since the last result: Cross x3')
            for _ in range(3):
                ask('pad CROSS 8')
                time.sleep(1.5)
            still['n'] = 0
    log('---- goalwalk %s min' % total)
    god = os.environ.get('GOALWALK_GOD') == '1'  # PCSX2: real battles, keep the party alive (dev "god 1")
    last_save, last_explore = 0.0, time.time()
    last_menu = ['']
    last_spend = [0.0]
    while time.time() - t_all < total * 60:
        if PINE:
            if ask('mode').strip() == 'explore':
                last_explore = time.time()
                if time.time() - last_save > 480 and pine_call('save'):
                    last_save = time.time()
                    log('PCSX2 savestate 2 saved')
            else:
                # a fight moving on (new menu lines) is no stall: PCSX2 fights at normal damage last 15 minutes and
                # the reload replayed one (15:08)
                ml = [l for l in ask('log 60').splitlines() if ' MENU ' in l]
                if ml and ml[-1] != last_menu[0]:
                    last_menu[0] = ml[-1]
                    last_explore = time.time()
            if ask('mode').strip() != 'explore' and time.time() - last_explore > 360 and last_save:
                log('not walking for 6 minutes: PCSX2 savestate 2 loaded: %s' % pine_call('load'))
                last_explore = time.time()
                time.sleep(5)
        if os.environ.get('GOALWALK_CALM', '1') == '1':
            ask('calm 1')  # no random battles (test only): the story's own fights still come (15:53)
        if god:
            ask('god 1')
            ask('kill 1')
        if ask('mode').strip() == 'explore' and time.time() - last_spend[0] > 1200:
            last_spend[0] = time.time()
            spend_points(log)
        for k in range(40):
            if unstick(k):
                break
            time.sleep(1.5)
        g, level, count = goals()
        hx, hy, hz = hero()
        # carried far (a warp, a level part, a film): goals given up on from the old place may be near now (Rohan's
        # south markers waited while the bot stood 100 m from them after the warp, 01:55)
        if last_pos[0] is not None and (hx - last_pos[0]) ** 2 + (hz - last_pos[1]) ** 2 > 150 ** 2:
            for t in g:
                if (t[1] - hx) ** 2 + (t[3] - hz) ** 2 < 200 ** 2 and t[0] in skipped:
                    skipped.pop(t[0], None)
                    log('   carried here: %s no longer waits' % t[0])
            save_waits()
        last_pos[0], last_pos[1] = hx, hz
        for t in g:  # markers kilometres away are parked (Blink_Gat at x 2700 in Helm's Deep, 09:55)
            if (t[1] - hx) ** 2 + (t[3] - hz) ** 2 > 1500 ** 2:
                skip(t[0])
        live = [t for t in g if not waiting(t[0])]
        if live:
            idle_since = None
        elif idle_since is None:
            idle_since = time.time()
        if not live and time.time() - idle_since > 60:
            # no goal (or every goal given up on) for a minute: the story waits for a door, a quest or rider trigger
            # (Elf Outpost door 06:58; the Rohan west-side riders 06:46)
            # fights first, then markers and other story places by distance; one not reached waits 15 minutes
            cands = [c for c in story_triggers(hx, hz, tried) if time.time() - story_wait.get(c, 0) > 900]
            # no way there now (the mod's reach flood over the level's whole ground; Rohan's Trigger_Sacked held the
            # bot 5 minutes at 32 m, 23:27): wait like a trigger not reached, check the nearest 12 in one call
            pos = trigger_positions()
            near = [c for c in cands[:12] if c in pos]
            if near:
                r = ask('reach ' + ' '.join('%.2f %.2f %.2f' % pos[c] for c in near)).split()
                for c, v in zip(near, r):
                    # -1 within the flood's window: no floor near the trigger at all (Trigger_Sacked 6 m under the
                    # ground at Rohan's river, 23:41): not a place to walk to either
                    close = (pos[c][0] - hx) ** 2 + (pos[c][2] - hz) ** 2 < 150 ** 2
                    if v == '0' or (v == '-1' and close):
                        story_wait[c] = time.time()
                        save_waits()
                        log('   no way to %s now: later' % c)
                cands = [c for c in cands if time.time() - story_wait.get(c, 0) > 900]
            if cands:
                name = cands[0]
                log('no live goal for a minute: story trigger %s (%d untried)' % (name, len(cands) - 1))
                ask('walktrig ' + name)
                t0 = time.time()
                while time.time() - t0 < each * 60:
                    time.sleep(2)
                    sp = speech()
                    if sp.startswith(ENDS):
                        break
                    unstick(int(time.time() - t0))
                said = speech()
                log('   %s (hero %.1f %.1f %.1f)' % (said, *hero()))
                same_place_check()
                if said.startswith(('Пришли', 'Почти пришли')):
                    tried.add(name)
                    open(tried_file, 'w', encoding='utf-8').write('\n'.join(sorted(tried)))
                else:
                    story_wait[name] = time.time()
                    save_waits()
                idle_since = time.time()
                continue
        if not g:
            log('no goal flagged (level %s, %d records); hero %.1f %.1f %.1f' % (level, count, hx, hy, hz))
            time.sleep(10)
            continue
        if not live:
            # every goal is waiting (given up on): no going back to them now, the story triggers get their turn after
            # a minute (Rohan's gate winches were picked again one second after their skip, 23:00)
            time.sleep(10)
            continue
        g.sort(key=lambda t: (t[1] - hx) ** 2 + (t[3] - hz) ** 2)
        # goals given up on go last for 15 minutes (Warg_Beacon behind the loaded ground held the bot, 05:20)
        g.sort(key=lambda t: waiting(t[0]))
        name = g[0][0]
        d = ((g[0][1] - hx) ** 2 + (g[0][3] - hz) ** 2) ** 0.5
        if fails.get(name, 0) >= 2:
            # the mod's fallback: select it in the scanner's quest list and Ctrl+End
            ask('key cat_next')
            ask('key cat_prev')
            for _ in range(5):
                if speech().startswith('Задания'):
                    break
                ask('key cat_next')
            ask('key next')
            ask('key tele')
            time.sleep(3)
            said = speech()
            log('TELEPORT to %s: %s' % (name, said))
            ask('pad CROSS 8')
            fails[name] = 0
            if not said.startswith('Телепорт:'):
                # the whole group near it waits too (7 gate winches past the closed Rohan bridge, 07:05)
                near = [t[0] for t in g if (t[1] - g[0][1]) ** 2 + (t[3] - g[0][3]) ** 2 < 150 ** 2]
                for nm in near:
                    skip(nm)
                log('   skip for 15 minutes: %s' % ', '.join(near))
            time.sleep(3)
            continue
        log('goal %s at %.1f %.1f %.1f, %.0f m; others: %s' % (name, g[0][1], g[0][2], g[0][3], d,
                                                                ', '.join(t[0] for t in g[1:]) or '-'))
        ask('walktrig ' + name)
        time.sleep(0.6)
        log('   ' + speech())
        t0, k, result = time.time(), 0, 'timeout'
        while time.time() - t0 < each * 60:
            time.sleep(2)
            s = speech()
            if s.startswith(ENDS):
                result = s
                break
            k += 1
            unstick(k)
            if k % 5 == 0 and ask('mode').strip() == 'explore':
                # the goal left the minimap (reached: a scene or a fight took over before "Пришли")
                if name not in [t[0] for t in goals()[0]]:
                    result = 'goal done (no longer on the map)'
                    break
        if result == 'timeout':
            ask('key walk')
        if result.startswith(('Пришли', 'Почти пришли')):
            ask('pad CROSS 8')
            time.sleep(2.5)
            result += ' + Cross: ' + speech()
            arrived[name] = arrived.get(name, 0) + 1
            if arrived[name] >= 2:  # reached twice and still a goal: it waits for something else (Warg_Beacon, 05:50)
                skip(name)
                arrived[name] = 0
                result += ' (skip 15 min)'
        else:
            fails[name] = fails.get(name, 0) + 1
        hx, hy, hz = hero()
        log('   result after %.0f s: %s (hero %.1f %.1f %.1f)' % (time.time() - t0, result, hx, hy, hz))
        if not result.startswith(('Пришли', 'Почти пришли')):
            same_place_check()
        events = [l for l in ask('log 300').split('\n')
                  if ('qu_completed' in l or ('qst_' in l and '_nm ->' in l and 'SCAN' not in l) or 'NAV level' in l)]
        for e in events[-6:]:
            log('   event ' + e[:150])


main()
