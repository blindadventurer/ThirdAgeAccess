"""Battle and after-battle speech, the game mode, and names of characters.

Proven on the dev copy, 2026-10-30 (NOTEBOOK.md, Battle facts; snapshots bt_*, bc_*, bd_*, res_*,
text logs of tools\\textlog.py):

- MODE_BATTLE is not 0 only during a battle; MODE_EXPLORE is 1 while the hero walks (0 with the
  Start menu open, in battle, on the title screen); after-battle screens ("Experience Earned",
  "Treasure Acquired") have MODE_SCREEN_A = MODE_SCREEN_B = 1 with no battle (title and Options
  have MODE_SCREEN_B = 0).
- Participants: entries of 0x18 bytes from PARTICIPANTS, a slot pointer at +8 (0 ends).
- Every character slot (party, enemy): HP at +0x9C, max HP at +0xD98, AP u16 at +0xA5E, max AP at
  +0xD9C, type at +0x88 (0x0D enemy), +0xAA0 points to its NPC record: class key, then 16-byte
  keys name (_nm), short name (_sn), hud name (_hn), race (_rc).
- Targeting: TARGET_COUNT is the number of characters an action is aimed at (0 when none: the
  player's choice and every attack), their slots follow from TARGETS ("Orc Slash" hit Berethor
  and Idrial: 2, cd05e0, cd1440; tools\textlog-style log 2026-10-30).
- DRAW_TEXT holds the last text the UI set, UTF-16: "Orc Sword Warrior", "102/102", "Fell Slash",
  "36 HP", "Missed!", then "Experience Earned", "Berethor", "+52 EXP" ... "+528 EXP", "Continue".
- Key -> text: the chosen language's string table sits above 0x00A00000 ("key\\0text\\0"); the
  other four languages also stay in RAM lower down (HYPOTHESIS: always so).
"""

import re
import struct
import threading
import time

MODE_BATTLE = 0x0035AFAC
MODE_EXPLORE = 0x003B1AE4
MODE_SCREEN_A = 0x003A3DE0
MODE_SCREEN_B = 0x003A3E18
PARTICIPANTS = 0x003A4980
TARGET_COUNT = 0x003A4EE4
TARGETS = 0x003A4EE8
DRAW_TEXT = 0x00416DD0
STRINGS_FROM = 0x00A00000
TYPE_ENEMY = 0x0D
TYPE_PARTY = 0x00630008   # a defeated enemy turns to 4 (wraiths after the first battle, snapshot pos_1)
POLL = 0.03
COUNTER_SETTLE = 0.35     # an EXP counter stops changing this long before it is spoken


MESSAGE_KIND = 0x003B2B88   # 1 question / notice, 2 quest journal, 3 tutorial tips, 0 none (menus.py)


def mode(ee):
    if ee.read32(MODE_BATTLE):
        return "battle"
    if ee.read32(MODE_EXPLORE) == 1:
        return "message" if ee.read32(MESSAGE_KIND) else "explore"
    if ee.read32(MODE_SCREEN_A) == 1 and ee.read32(MODE_SCREEN_B) == 1:
        return "results"
    return "other"


class Names:
    """NPC record keys -> text in the chosen language, cached."""

    def __init__(self, ee, log):
        self.ee = ee
        self.log = log
        self.cache = {}
        self.data = None

    def text(self, key):
        if key in self.cache:
            return self.cache[key]
        if self.data is None:
            self.data = self.ee.snapshot()
        k = b"\0" + key.encode("ascii") + b"\0"
        out = self._find(k)
        if not out:
            self.data = self.ee.snapshot()       # the table may have been loaded since
            out = self._find(k)
        self.cache[key] = out
        self.log("NAMES %s -> %s" % (key, out or "(not found)"))
        return out

    def _find(self, k):
        """The first copy of the key followed by real text (key lists repeat keys with nothing
        or another key after them, e.g. "qst_1101_nm")."""
        at = self.data.find(k, STRINGS_FROM)
        while at >= 0:
            text = self.data[at + len(k):at + len(k) + 160].split(b"\0", 1)[0]
            if text and not re.fullmatch(rb"[a-z0-9_]+", text):
                return text.decode("utf-8", "replace")
            at = self.data.find(k, at + 1)
        return ""

    def of(self, slot):
        """Spoken name of a character slot: the short name for the party, the full one for enemies."""
        rec = self.ee.read32(slot + 0xAA0)
        if not 0x00100000 <= rec < 0x02000000:
            return ""
        raw = self.ee.read(rec, 0x50)
        nm = raw[0x10:0x20].split(b"\0", 1)[0].decode("ascii", "replace")
        sn = raw[0x20:0x30].split(b"\0", 1)[0].decode("ascii", "replace")
        enemy = self.ee.read32(slot + 0x88) == TYPE_ENEMY
        return self.text(nm if enemy or not sn else sn) or self.text(nm) or nm


def stats(ee, slot):
    hp, = struct.unpack("<i", ee.read(slot + 0x9C, 4))
    hpmax, apmax = struct.unpack("<ii", ee.read(slot + 0xD98, 8))
    ap, = struct.unpack("<H", ee.read(slot + 0xA5E, 2))
    return hp, hpmax, ap, apmax


def draw_text(ee):
    raw = ee.read(DRAW_TEXT, 0x200)
    end = next((i for i in range(0, len(raw) - 1, 2) if raw[i:i + 2] == b"\0\0"), len(raw))
    return raw[:end].decode("utf-16-le", errors="replace").replace("_", " ").strip()


class BattleReader:
    def __init__(self, ee, speech, log):
        self.ee = ee
        self.speech = speech
        self.log = log
        self.names = Names(ee, log)
        self.mode = None
        self.aim = ()               # slots aimed at, last seen
        self.aimed = ()             # the last non-empty aim
        self.text = None
        self.pending = None         # (shape, text, time) of a counting text not spoken yet
        self.enemy_pos = -1         # PageDown / PageUp position in the enemy list

    # --- participants --------------------------------------------------------------------------
    def participants(self):
        """Party first, then enemies by their runtime number (+0x80): the table itself is
        reordered by the turn queue (snapshot bd_2), which would renumber the enemies."""
        slots = []
        for k in range(12):
            slot = self.ee.read32(PARTICIPANTS + k * 0x18 + 8)
            if not 0x00100000 <= slot < 0x02000000:
                break
            slots.append(slot)
        party = [s for s in slots if self.ee.read32(s + 0x88) == TYPE_PARTY]
        enemies = sorted((s for s in slots if self.ee.read32(s + 0x88) == TYPE_ENEMY), key=lambda s: self.ee.read32(s + 0x80))
        return party + enemies

    def enemies(self):
        return [s for s in self.participants() if self.ee.read32(s + 0x88) == TYPE_ENEMY]

    def label(self, slot):
        """Name, with a number when several enemies share it ("Ringwraith Shadow Captain 2")."""
        name = self.names.of(slot) or "без имени"
        if self.ee.read32(slot + 0x88) != TYPE_ENEMY:
            return name
        same = [s for s in self.enemies() if self.names.of(s) == name]
        if len(same) > 1 and slot in same:
            return "%s %d" % (name, same.index(slot) + 1)
        return name

    def describe(self, slot, ap=False):
        hp, hpmax, cur_ap, apmax = stats(self.ee, slot)
        if hp <= 0 and self.ee.read32(slot + 0x88) == TYPE_ENEMY:
            return "%s, повержен" % self.label(slot)
        text = "%s, здоровье %d" % (self.label(slot), hp)
        if hpmax > 0:
            text += " из %d" % hpmax
        if ap:
            text += ", очки действий %d" % cur_ap
        return text

    def _say(self, text, interrupt, why):
        self.log("BATTLE %s: %s" % (why, text))
        self.speech.speak(text, interrupt)

    # --- polling -------------------------------------------------------------------------------
    def poll(self):
        m = mode(self.ee)
        if m != self.mode:
            self.log("MODE %s -> %s" % (self.mode, m))
            if m == "battle":
                self.aim = ()
                self.aimed = ()
                self.text = draw_text(self.ee)
                self.enemy_pos = -1
                self._say("Бой. " + ", ".join(self.describe(s) for s in self.enemies()), False, "start")
            if m == "results":
                self.text = draw_text(self.ee)     # the last battle figure ("28/102") is not news
            self.mode = m
        if m == "battle":
            self._battle()
        elif m == "results":
            self._results()
        self._flush()

    def targets(self):
        n = self.ee.read32(TARGET_COUNT)
        if not 0 < n <= 8:
            return ()
        slots = struct.unpack("<%dI" % n, self.ee.read(TARGETS, 4 * n))
        return tuple(s for s in slots if 0x00100000 <= s < 0x02000000)

    def _battle(self):
        aim = self.targets()
        if aim != self.aim:
            before = self.aim
            self.aim = aim
            if aim:
                self.aimed = aim
                self._say("Цель: " + ". ".join(self.describe(s) for s in aim), True, "target")
            elif before:
                self._say(". ".join(self.describe(s) for s in before), False, "after")
        text = draw_text(self.ee)
        if text != self.text:
            self.text = text
            if aim and text:
                self._battle_text(text)

    def _battle_text(self, text):
        if re.fullmatch(r"\d+(/\d+)?", text):
            return                              # HP figures: spoken from the slot instead
        if any(text == self.names.of(s) for s in self.aimed):
            return
        self._say(text, False, "text")

    def _results(self):
        text = draw_text(self.ee)
        if text == self.text or not text:
            return
        self.text = text
        shape = re.sub(r"\d+", "#", text)
        if self.pending and self.pending[0] != shape:
            self._say(self.pending[1], False, "results")
        self.pending = (shape, text, time.time()) if "#" in shape else None
        if self.pending is None:
            self._say(text, False, "results")

    def _flush(self):
        if self.pending and time.time() - self.pending[2] > COUNTER_SETTLE:
            self._say(self.pending[1], False, "results")
            self.pending = None

    def run(self, alive):
        while alive():
            try:
                self.poll()
            except OSError as e:
                self.log("BATTLE read failed: %r" % (e,))
                time.sleep(1)
            time.sleep(POLL)

    # --- keys ----------------------------------------------------------------------------------
    def party_status(self):
        party = [s for s in self.participants() if self.ee.read32(s + 0x88) == TYPE_PARTY]
        text = ". ".join(self.describe(s, ap=True) for s in party) or "Отряд не найден"
        self._say(text, True, "party")

    def enemy_key(self, step):
        """step 1 next, -1 previous. Outside battle the table keeps the last battle (res_3)."""
        enemies = self.enemies()
        if not enemies or self.mode != "battle":
            self._say("Врагов нет", True, "enemies")
            return
        if self.enemy_pos < 0:
            self.enemy_pos = 0 if step > 0 else len(enemies) - 1
        else:
            self.enemy_pos = (self.enemy_pos + step) % len(enemies)
        s = enemies[self.enemy_pos]
        self._say("%s, %d из %d" % (self.describe(s), self.enemy_pos + 1, len(enemies)), True, "enemies")

    def repeat_target(self):
        if self.mode == "battle" and self.aimed:
            self._say(". ".join(self.describe(s) for s in self.aimed), True, "repeat")
        else:
            self.enemy_key(1 if self.enemy_pos < 0 else 0)
