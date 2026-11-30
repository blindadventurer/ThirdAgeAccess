"""Speaks the selected item of the game's menus, read from PS2 RAM.

Every menu of the game (language select, pop-up dialogs, title menu, battle
action list, Start menu...) is a C++ object in the game's .bss, between
0x003AF000 and 0x003B5000, found 2026-10-30 by RAM snapshot diffs
(tools\\ndiff.py, cdiff.py):

- the object's base class word is 0x003810B0 or 0x003810D8 (call its address P);
- P+0x04 and P+0x08 point to its Apt clip name and update function name
  ("iTitle" / "UpdateStartItem", "iMain" / "UpdatePartyItem"...): the menu's name;
- P+0x18 holds the selected index (P+0x14 an item id; -1 = menu never opened);
- P-0x0C is 1 once the menu was activated, 0 while it is only prepared (the title menu
  gets index 0 while the language select is still on screen; self-test 02:52:15);
- the item array pointer and count sit at P+0x24/P+0x28 (class 0x003810D8) or at
  P+0x8C/P+0x90 (class 0x003810B0);
- right after them (P+0x30 or P+0x98) a scratch item starts with the item class
  word, which tells the layout of every entry of the array (LAYOUTS).

Pop-up messages ("You received an Epic Scene...", memory card warnings, loot from a chest
"Berethor:  3rd Age Gondorian Scouting Shield"): the word at MESSAGE_SHOWN points to the message
box on screen, 0 when none is shown; its text follows the class words 0x0038CFC8 0x0038CFD8
(questions) or 0x0038CF58 0x0038CF68 (notices) inside the box. MESSAGE_KIND is 1 while one of
these is on screen, 0 once it is closed (the pointer may stay), 3 while tutorial tips are queued: then the pointer holds the NEXT tip, not the one on screen
(snapshots tut_0..2), so tips are not read yet.

Label strings live in the game's own string table, already in the game's
language, UTF-8. A menu that is no longer shown keeps its values, so the reader
speaks only on a change: the selected index, the item array or the label changed.
"""

import re
import struct
import time

REGION = (0x003AF000, 0x6000)
BASES = {0x003810B0: (0x8C, 0x98), 0x003810D8: (0x24, 0x30)}   # base class -> (array offset, scratch item offset)
MESSAGE_SHOWN = 0x003B2B94
MESSAGE_KIND = 0x003B2B88
MESSAGE_TEXT_MARKS = (struct.pack("<II", 0x0038CFC8, 0x0038CFD8), struct.pack("<II", 0x0038CF58, 0x0038CF68))
KINDS_SHOWN = (1, 2)   # 1 question, loot or card message, 2 "Quest Journal updated"; 0 = none (the pointer may stay)
KIND_TIP = 3            # tutorial tips: the pointer holds the NEXT tip; the text on screen is in DRAW_TEXT
DRAW_TEXT = 0x00416DD0  # UTF-16 copy of the last text the UI set (tips, menu items, battle names)

POLL = 0.05
# Menus whose activated word (P-0x0C) stays 0 while they are on screen: Use Item list (snapshot ui_0).
ACTIVE_ANYWAY = ("iItems",)
RAW_KEY = re.compile(r"[a-z0-9]+(_[a-z0-9]+)+")
# Start menu tab index (iNavm) -> clips of the screen it shows: 0 Menu (commands and party),
# 1 Stats, 2 Equip, 3 Use Item, 4 Skills, 5 Quests, 6 Scenes, 7 Options (logs 2026-10-30).
TAB_SCREENS = {0: ("iMain",), 1: ("iStat",), 2: ("iInv",), 3: ("iItems",), 4: ("iSkill",), 5: ("iQuest",),
               6: ("iStory",), 7: ("iOptions",)}
NAVM = 0x003B1E28    # the Start menu tab bar
BATTLE_TARGETS = 0x003A4EE4   # number of characters an action is aimed at (battle.py)
QUEUE_WINDOW = 0.4   # a line from another menu this soon after the last one queues instead of cutting it


def u32(b, o):
    return struct.unpack_from("<I", b, o)[0]


def inline(b, o, n=0x40):
    return b[o:o + n].split(b"\0", 1)[0].decode("utf-8", errors="replace").strip()


# Entry readers: (entry bytes, string reader) -> (label, hint). Layouts from RAM dumps
# of each screen on the dev copy, 2026-10-30.
def read_language(e, s):     # id, key "titl_ENG", ?, text ptr, style
    return s(u32(e, 0x10)), ""


def read_title(e, s):        # id, text ptr, style, 0
    return s(u32(e, 4)), ""


def read_popup(e, s):        # id, text[0x40], style
    return inline(e, 4), ""


def read_slot(e, s):         # save slot: index, slot number, "-ActName", place ptr, style, % done (HYPOTHESIS), play time inline at +0x19
    place = s(u32(e, 0x0C))
    if place == "EMPTY":
        return "%d, пусто" % u32(e, 4), ""
    return "%d, %s, время %s" % (u32(e, 4), place, inline(e, 0x19, 12)), ""


def read_equip_slot(e, s):   # Equip screen slots: ?, ?, label ptr "Helm: None equipped", slot name ptr, help ptr, style (snapshot eq_0)
    label, slot = s(u32(e, 8)), s(u32(e, 0x0C)).strip()
    if slot and ":" not in label:
        label = "%s: %s" % (slot, label)
    return label, s(u32(e, 0x10))


def read_item(e, s):         # inventory and equipment lists: code "Pot1", ?, name ptr, style, "lEquip"/"lUnequip", description ptr, icon (snapshot ui_0)
    return s(u32(e, 8)), s(u32(e, 0x14))   # the count shown on screen is not in the entry (+0x1C is 2 for every item)


def read_skill_cat(e, s):    # Skills tab categories: code "GSpr", skill being learned ptr, category ptr, style, "lEquip", category (snapshot sk_1)
    cat, learning = s(u32(e, 8)), s(u32(e, 4))
    return ("%s, изучается %s" % (cat, learning) if learning else cat), ""


SKILL_STATE = {"lLearned": "изучено", "lLearning": "изучается", "lLocked": "закрыто"}


def read_skill(e, s):        # Skills list: style, 0, 0, code "Fspr", name, description, icon, state ptr ("lLearned"), ?, done, needed (snapshot sk_1)
    state = SKILL_STATE.get(s(u32(e, 0x1C)), "")
    done, need = struct.unpack_from("<ii", e, 0x24)
    label = s(u32(e, 0x10))
    if state == "изучается" and 0 < need < 1000:
        state += " %d из %d" % (done, need)
    return (label + ", " + state if state else label), s(u32(e, 0x14))


def read_chapter(e, s):      # Quests tab chapters: id, name ptr ("Eregion", "Locked"), style, ?, description ptr, "  0%" inline (snapshot qu_0)
    return "%s, %s" % (s(u32(e, 4)), inline(e, 0x14, 8)), s(u32(e, 0x10))


def read_quest(e, s):        # Quests tab: code "1101", name ptr, style, description ptr, objective ptr, status ptr ("Started")
    name, status = s(u32(e, 4)), s(u32(e, 0x14))
    goal, text = s(u32(e, 0x10)), s(u32(e, 0x0C))
    return (name + ", " + status if status else name), ". ".join(t for t in (goal, text) if t)


def read_action(e, s):       # code "Aspr", name ptr, style, hint ptr, ..., AP cost at +0x24 (-1 for a category)
    name = s(u32(e, 4))
    cost = struct.unpack_from("<i", e, 0x24)[0]
    if 0 < cost < 1000:
        name += ", %d очков действий" % cost
    return name, s(u32(e, 0x0C))


def read_status(e, s):       # battle: the party member highlighted (whose turn, or aimed at), name ptr at +8
    return s(u32(e, 8)), ""


def read_option(e, s):       # id, has two values, value index, name ptr, style, value 0 ptr, value 1 ptr, help ptr, fixed text ptr
    name = s(u32(e, 0x0C))
    if u32(e, 4):
        value = s(u32(e, 0x14 + 4 * (u32(e, 8) & 1)))
    else:
        value = s(u32(e, 0x20))
    return "%s: %s" % (name, value) if value else name, s(u32(e, 0x1C))


def read_command(e, s):      # Start menu commands and tabs: ?, name ptr, style, ...
    return s(u32(e, 4)), ""


def read_party(e, s):        # index, name ptr, style, HP "177/177" inline at +0x0C, AP "65/65" inline at +0x1C
    return "%s, здоровье %s, очки действий %s" % (s(u32(e, 4)), inline(e, 0x0C, 0x10), inline(e, 0x1C, 0x10)), ""


def read_ability(e, s):      # index, name ptr "Strength:", description ptr, style, value, base value
    return "%s %d" % (s(u32(e, 4)), u32(e, 0x10)), s(u32(e, 8))


# item class word -> (entry size, reader)
LAYOUTS = {
    0x003804C8: (0x18, read_language),
    0x00380558: (0x10, read_title),      # also the "More" sub-menu
    0x00380720: (0x48, read_popup),
    0x00380920: (0x28, read_action),
    0x00380C58: (0x20, read_chapter),    # iQuest.UpdateChapterItem
    0x00380CA0: (None, read_quest),      # iQuest.UpdateQuestItem, size unknown (one quest seen)
    0x00380DC0: (0x18, read_skill_cat),  # iSkill.UpdateCatItem
    0x00380D78: (0x4C, read_skill),      # iSkill.UpdateSklItem
    0x00380D30: (0x3C, read_item),       # iItems / iInv.UpdateWeaItem
    0x00380CE8: (0x20, read_equip_slot), # iInv.UpdateCatItem, Equip slots
    0x0037E610: (0x80, read_slot),       # iCard save / load slots (snapshot card_0)
    0x00380968: (0x24, read_status),     # slot, id, name ptr, style, HP, HP, AP, AP, ? (snapshot bs_0)
    0x00380BC8: (0x24, read_option),
    0x00380E98: (0x44, read_command),
    0x00380E50: (0x38, read_party),
    0x00380E08: (0x18, read_ability),
}


class MenuReader:
    def __init__(self, ee, speech, log, baseline=False):
        """baseline=True: what is selected at the first poll is logged, not spoken (tests that
        attach to a game already in a menu). The launcher starts before the game's first menu,
        so it speaks everything; its first line queues behind the "mod loaded" sentence."""
        self.ee = ee
        self.speech = speech
        self.log = log
        self.last = {}          # P -> (index, array, label)
        self.tab = None         # Start menu tab last seen
        self.message = None     # (box address, text) of the pop-up message on screen
        self.first = baseline
        self.spoken = False
        self.last_time = 0.0
        self.last_source = None
        self.last_text = None

    def _string(self, addr, limit=200):
        if not 0x00100000 <= addr < 0x02000000:
            return ""
        return inline(self.ee.read(addr, limit), 0, limit)

    def _say(self, source, text, interrupt):
        now = time.time()
        if text == self.last_text and now - self.last_time < 1.0:
            return      # entering Options from the Start menu: the command, then the tab, both "Options"
        self.last_text = text
        if interrupt and source != self.last_source and now - self.last_time < QUEUE_WINDOW:
            interrupt = False
        self.speech.speak(text, interrupt and self.spoken)
        self.spoken = True
        self.last_time = now
        self.last_source = source

    def _menus(self, data):
        base, size = REGION
        for off in range(0, size - 0xC0, 4):
            cls = u32(data, off)
            if cls in BASES:
                yield base + off, off, BASES[cls]

    def _name(self, data, off):
        return "%s.%s" % (self._string(u32(data, off + 4), 32), self._string(u32(data, off + 8), 32))

    def _label(self, data, off, arr_off, item_off, index):
        arr, count = struct.unpack_from("<II", data, off + arr_off)
        item_cls = u32(data, off + item_off)
        layout = LAYOUTS.get(item_cls)
        if not (0 <= index < count <= 64) or not arr:
            return arr, None, None, item_cls
        if layout is None:
            return arr, "", "", item_cls
        stride, reader = layout
        if stride is None:      # entry size unknown: find the index-th entry by its shape
            at = self._nth_quest(arr, index)
            if at is None:
                return arr, "", "", item_cls
            label, hint = reader(self.ee.read(at, 0x20), self._string)
        else:
            label, hint = reader(self.ee.read(arr + index * stride, stride), self._string)
        return arr, label, hint, item_cls

    def _nth_quest(self, arr, index):
        """Quest entries start with a 4-digit code ("1101"), then a name pointer and the style
        word 0x0038xxxx; only one quest was seen, so the size between entries is not known."""
        raw = self.ee.read(arr, 0x1000)
        n = 0
        for o in range(0, len(raw) - 12, 4):
            code, name, style = struct.unpack_from("<III", raw, o)
            if all(0x30 <= b <= 0x39 for b in raw[o:o + 4]) and 0x00100000 <= name < 0x02000000                     and 0x00380000 <= style < 0x00390000:
                if n == index:
                    return arr + o
                n += 1
        return None

    def _message(self):
        kind = self.ee.read32(MESSAGE_KIND)
        if kind == KIND_TIP:
            raw = self.ee.read(DRAW_TEXT, 0x400)
            end = next((i for i in range(0, len(raw) - 1, 2) if raw[i:i + 2] == b"\0\0"), len(raw))
            box, text = DRAW_TEXT, raw[:end].decode("utf-16-le", errors="replace").replace("_", " ").strip()
        else:
            box = self.ee.read32(MESSAGE_SHOWN)
            if not 0x00100000 <= box < 0x02000000 or kind not in KINDS_SHOWN:
                self.message = None
                return None
            raw = self.ee.read(box, 0x200)
            text = ""
            for mark in MESSAGE_TEXT_MARKS:
                at = raw.find(mark)
                if at >= 0:
                    text = inline(raw, at + 8, 0x180).replace("_", " ")
                    break
        text = text.replace("\\n", " ").replace("  ", " ")      # the game's texts carry a literal "\n"
        if (box, text) == self.message or not text:
            return None
        self.message = (box, text)
        return text

    def poll(self):
        data = self.ee.read(*REGION)
        message = self._message()
        changed = []
        # A new tab: its screen's menus speak again even when they did not change (returning to
        # Quests kept the same quest list and stayed silent, dev test 2026-10-30).
        tab = struct.unpack_from("<i", data, NAVM - REGION[0] + 0x18)[0]
        if tab != self.tab and u32(data, NAVM - REGION[0] - 0x0C) == 1:
            if self.tab is not None:
                for p, off, _ in self._menus(data):
                    if self._name(data, off).split(".")[0] in TAB_SCREENS.get(tab, ()):
                        self.last.pop(p, None)
            self.tab = tab
        for p, off, (arr_off, item_off) in self._menus(data):
            index = struct.unpack_from("<i", data, off + 0x18)[0]
            if struct.unpack_from("<i", data, off + 0x14)[0] == -1 or (
                    u32(data, off - 0x0C) != 1 and self._name(data, off).split(".")[0] not in ACTIVE_ANYWAY):
                self.last.pop(p, None)
                continue
            arr, label, hint, item_cls = self._label(data, off, arr_off, item_off, index)
            if label is None:
                continue
            key = (index, arr, label)
            if self.last.get(p) != key:
                self.last[p] = key
                changed.append((p, index, arr, label, hint, item_cls))
        if self.first:     # what is on screen when the mod starts is baseline, not news
            self.first = False
            for p, index, arr, label, hint, item_cls in changed:
                self.log("MENU baseline P=%08x %s index=%d class=%08x label=%s"
                         % (p, self._name(data, p - REGION[0]), index, item_cls, label))
            return
        if message:
            self.log("MESSAGE %s" % message)
            self._say("message", message, True)
        # Several menus can change in one poll (a turn starts: the character's name, then the
        # action list): the first interrupts, the others queue behind it, in memory order.
        # Three or more at once is the Start menu being built (player test 2026-10-30 15:24:53:
        # the hidden Quests and Options screens spoke too): then only the tab (iNavm) and the
        # menus of the screen that tab shows are spoken; with no tab among them, only the first.
        rebuilt = len(changed) >= 3
        clips = {p: self._name(data, p - REGION[0]).split(".")[0] for p, *_ in changed}
        tab = next((index for p, index, *_ in changed if clips[p] == "iNavm"), None)
        shown = TAB_SCREENS.get(tab, ())
        for n, (p, index, arr, label, hint, item_cls) in enumerate(changed):
            if tab is None:
                quiet = rebuilt and n > 0
            else:
                quiet = rebuilt and clips[p] != "iNavm" and clips[p] not in shown
            self.log("MENU%s P=%08x %s index=%d array=%08x class=%08x label=%s hint=%s"
                     % (" quiet" if quiet else "", p, self._name(data, p - REGION[0]), index, arr, item_cls, label, hint))
            if quiet or not label:      # an item layout not decoded yet: logged for Claude, not spoken
                continue
            if item_cls == 0x00380968 and self.ee.read32(BATTLE_TARGETS) > 0:
                continue                # the status panel follows the enemy's aim: battle.py names the targets
            # whose turn it is queues behind the battle lines (damage, HP after the hit)
            self._say(p, label, n == 0 and not message and item_cls != 0x00380968)
            if hint and not RAW_KEY.fullmatch(hint):      # "cpp_ub_dsc": a text the game never filled in
                self.speech.speak(hint, False)

    def run(self, alive):
        while alive():
            try:
                self.poll()
            except OSError as e:
                self.log("MENU read failed: %r" % (e,))
                time.sleep(1)
            time.sleep(POLL)
