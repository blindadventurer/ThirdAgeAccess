"""Scanner: what is around the hero, nearest first (PageDown next, PageUp previous, Home repeat,
F12 writes scan_dump.txt). Proven on the dev copy 2026-10-30 (NOTEBOOK.md, World and positions):

- the word at HEAD points to the first slot of the level's entity pool; each slot's +0x00 is the
  next slot (0 ends the chain), position x, y (height), z at +0x40, name id at +0x84, type at +0x88;
  empty slots have name id 0;
- the name id is a key of the level's "Cnam" table (tag bytes "manC", then size, ?, count, then
  count entries of id u32 + name[28]);
- type 0x22 = containers (EregionChest_NN, Container_Invisible_NN, gamesaveNN, *_Buffer_N parked at
  height -200), 0x00 = map markers MapBlink_*, 0x06 = blockers, 0x19 = sound sources;
- a container is open when +0x174 is 0 (Chest_054: 2 -> 0 and +0x178 1 -> 2 when opened);
- hero position at HERO_POS; directions are said from the camera's forward vector (CAMERA_FWD,
  the way the stick's "up" walks), the hero's facing (HERO_FWD) when the camera vector is unusable;
  screen right is forward turned by -90 degrees: (-fz, fx).
Ctrl+PageDown / Ctrl+PageUp change the category (all, chests, save points, quests, zone links).
Distances are metres (the hero's collision box is 1.73 high).
"""

import math
import os
import struct
import time

import battle

HEAD = 0x003BA118
HERO_POS = 0x003D0AB0
HERO_FWD = 0x003A6ED0
CAMERA_FWD = 0x003B5370
SLOT_READ = 0x180
HANDLE_SIG = struct.pack("<I", 0x00020AF0)
REFRESH_AGE = 3.0       # seconds
REFRESH_MOVE = 5.0      # metres
SAME_FLOOR = 3.0        # metres of height
DUMP_PATH = os.path.join(os.path.dirname(os.path.abspath(__file__)), "scan_dump.txt")

CATEGORIES = [(None, "Всё"), ("chest", "Сундуки и тайники"), ("save", "Точки сохранения"),
              ("quest", "Задания"), ("link", "Переходы")]
SECTORS = ["впереди", "впереди справа", "справа", "сзади справа", "сзади", "сзади слева", "слева", "впереди слева"]


def metres(n):
    n = int(round(n))
    if n % 10 == 1 and n % 100 != 11:
        return "%d метр" % n
    if n % 10 in (2, 3, 4) and n % 100 not in (12, 13, 14):
        return "%d метра" % n
    return "%d метров" % n


def split_words(s):
    out = ""
    for i, ch in enumerate(s):
        if i and ch.isupper() and not s[i - 1].isupper():
            out += " "
        out += ch
    return out.replace("_", " ").strip()


# Map markers of chapter 1 -> quest name keys. The level's name table lists QstMsg_EquipOtpst,
# DefCarav, ResCah, ElfAlt, IdtoLoth, RecMap, FindHad, WesMoria, EntMoria in this order, the same
# order and meaning as quests 1101-1109 ("Journey to the Elf Outpost", "Defend the Elf Caravan",
# "Rescue at Caradhras Pass", "Find an Elf Healing Altar", "Help Idrial to Lothlorien",
# "Reclaim Elrond's Map", "Find Hadhod the Dwarf", "Find Moria's West Gate", "Enter Into Moria").
MARKER_QUESTS = {"EquipOtpst": "qst_1101_nm", "DefCarav": "qst_1102_nm", "ResCah": "qst_1103_nm",
                 "ElfAlt": "qst_1104_nm", "RecMap": "qst_1106_nm", "FindHad": "qst_1107_nm",
                 "WesMoria": "qst_1108_nm"}


def classify(name, etype):
    """(spoken kind, is a container, category) for an entity the player can use, None for the rest."""
    if etype == 0x22:
        if "Buffer" in name:
            return None
        if name.startswith("gamesave"):
            return "Точка сохранения", False, "save"
        if name.startswith("Container_Invisible"):
            return "Тайник", True, "chest"
        if "Chest" in name:
            return "Сундук", True, "chest"
        return "Контейнер", True, "chest"
    if etype == 0x00 and name.startswith("MapBlink_"):
        return "Метка задания: " + split_words(name[len("MapBlink_"):]), False, "quest"
    return None


class Scanner:
    def __init__(self, ee, speech, log):
        self.ee = ee
        self.speech = speech
        self.log = log
        self.names = {}
        self.names_at = None
        self.names_count = 0
        self.head = None
        self.entries = []        # dicts: slot, id, name, kind, container, pos
        self.built_at = 0.0
        self.built_pos = None
        self.selected = None     # name id of the entry last spoken
        self.texts = battle.Names(ee, log)    # string table lookups (quest names)
        self.cat = 0             # index in CATEGORIES

    # --- memory -----------------------------------------------------------------------------
    def _u32(self, a):
        return self.ee.read32(a)

    def _hero(self):
        x, y, z = struct.unpack("<3f", self.ee.read(HERO_POS, 12))
        for at in (CAMERA_FWD, HERO_FWD):
            fx, _, fz = struct.unpack("<3f", self.ee.read(at, 12))
            n = math.hypot(fx, fz) if math.isfinite(fx) and math.isfinite(fz) else 0
            if n > 0.2:
                return (x, y, z), (fx / n, fz / n)
        return (x, y, z), (0.0, 1.0)

    def level_key(self):
        """A name for the current level's map file: its name count and first names."""
        self._load_names()
        if not self.names:
            return None
        first = [self.names[k] for k in sorted(self.names)[:2]]
        return "%d_%s" % (len(self.names), "_".join(first))

    def _load_names(self):
        """Find the level's Cnam table (the largest one; a small global one also exists)."""
        if self.names_at is not None:
            raw = self.ee.read(self.names_at, 16)
            if raw[:4] == b"manC" and struct.unpack_from("<I", raw, 12)[0] == self.names_count:
                return
        t = time.time()
        data = self.ee.snapshot()
        best = None
        at = data.find(b"manC")
        while at >= 0:
            count = struct.unpack_from("<I", data, at + 12)[0]
            if 100 <= count <= 20000 and (best is None or count > best[1]):
                best = (at, count)
            at = data.find(b"manC", at + 4)
        self.names = {}
        if best:
            at, count = best
            for k in range(count):
                e = at + 16 + k * 0x20
                nid = struct.unpack_from("<I", data, e)[0]
                self.names[nid] = data[e + 4:e + 0x20].split(b"\0")[0].decode("ascii", "replace")
            self.names_at = at
            self.names_count = count
        else:
            self.names_at = None
        self.log("SCAN names: table %s, %d names, %.0f ms"
                 % ("%08x" % self.names_at if self.names_at is not None else "not found", len(self.names),
                    (time.time() - t) * 1000))

    def _walk(self):
        """Every live slot of the pool: (slot, name id, type, position, raw slot bytes)."""
        head = self._u32(HEAD)
        out = []
        n, seen = head, set()
        while 0x00100000 <= n < 0x02000000 and n not in seen and len(seen) < 2000:
            seen.add(n)
            raw = self.ee.read(n, SLOT_READ)
            nid, etype = struct.unpack_from("<II", raw, 0x84)
            if nid:
                out.append((n, nid, etype, struct.unpack_from("<3f", raw, 0x40), raw))
            n = struct.unpack_from("<I", raw, 0)[0]
        return head, out

    def _rebuild(self, hero):
        t = time.time()
        head = self._u32(HEAD)
        if head != self.head:
            if self.head is not None:
                self.log("SCAN area change: head %08x -> %08x" % (self.head, head))
            self.head = head
            self.selected = None
        self._load_names()
        head, slots = self._walk()
        entries = []
        for slot, nid, etype, pos, raw in slots:
            name = self.names.get(nid, "")
            c = classify(name, etype)
            if c is None:
                continue
            key = MARKER_QUESTS.get(name[len("MapBlink_"):]) if name.startswith("MapBlink_") else None
            if key and self.texts.text(key):
                c = ("Метка задания: " + self.texts.text(key),) + c[1:]
            entries.append({"slot": slot, "id": nid, "name": name, "kind": c[0], "pos": pos, "pos_at": slot + 0x40,
                            "check_at": slot + 0x84, "state_at": slot + 0x174 if c[1] else None, "cat": c[2],
                            "opened": c[1] and struct.unpack_from("<I", raw, 0x174)[0] == 0})
        entries += self._handles()
        want = CATEGORIES[self.cat][0]
        if want:
            entries = [e for e in entries if e["cat"] == want]
        hx, hy, hz = hero

        def order(e):
            x, y, z = e["pos"]
            d = math.sqrt((x - hx) ** 2 + (y - hy) ** 2 + (z - hz) ** 2)
            return (e["opened"], abs(y - hy) >= SAME_FLOOR, d)     # opened chests last

        entries.sort(key=order)
        self.entries = entries
        self.built_at = time.time()
        self.built_pos = hero
        self.log("SCAN rebuild: head %08x, %d slots, %d entries, %.1f ms"
                 % (head, len(slots), len(entries), (time.time() - t) * 1000))

    def _handles(self):
        """Zone links among the level's trigger handles (signature HANDLE_SIG at +0x24, name id at +4,
        placement blob at +0x1C with the position at blob+0x70; tools/handles.py, 228 handles in
        chapter 1). Only Trig_*Teleport* are kept, spoken as "Переход" (HYPOTHESIS: they are the
        places that move the hero to another part of the area)."""
        data = self.ee.snapshot()
        out = []
        at = data.find(HANDLE_SIG)
        while at >= 0:
            q = at - 0x24
            if q >= 0 and q % 4 == 0:
                nid, blob = struct.unpack_from("<I", data, q + 4)[0], struct.unpack_from("<I", data, q + 0x1C)[0]
                name = self.names.get(nid, "")
                if "Teleport" in name and 0x00100000 <= blob < 0x02000000 - 0x80:
                    pos = struct.unpack_from("<3f", data, blob + 0x70)
                    out.append({"slot": q, "id": nid, "name": name, "kind": "Переход", "pos": pos,
                                "pos_at": blob + 0x70, "check_at": q + 4, "state_at": None, "cat": "link",
                                "opened": False})
            at = data.find(HANDLE_SIG, at + 4)
        return out

    def _live(self, e):
        """(position, opened) read now, or None when the entry no longer holds the same object."""
        if self._u32(e["check_at"]) != e["id"]:
            return None
        pos = struct.unpack("<3f", self.ee.read(e["pos_at"], 12))
        opened = e["state_at"] is not None and self._u32(e["state_at"]) == 0
        return pos, opened

    # --- speech -----------------------------------------------------------------------------
    def _phrase(self, e, hero, fwd, k):
        live = self._live(e)
        if live is None:
            return None
        (x, y, z), opened = live
        hx, hy, hz = hero
        dx, dy, dz = x - hx, y - hy, z - hz
        d = math.sqrt(dx * dx + dy * dy + dz * dz)
        parts = [e["kind"]]
        if opened:
            parts.append("открыт")
        if d < 1.5:
            parts.append("рядом")
        else:
            parts.append(metres(d))
            fx, fz = fwd
            ahead = dx * fx + dz * fz
            right = dx * -fz + dz * fx
            ang = math.degrees(math.atan2(right, ahead)) % 360
            parts.append(SECTORS[int((ang + 22.5) // 45) % 8])
        if dy >= SAME_FLOOR:
            parts.append("выше")
        elif dy <= -SAME_FLOOR:
            parts.append("ниже")
        parts.append("%d из %d" % (k + 1, len(self.entries)))
        return ", ".join(parts)

    def _speak_at(self, k, hero, fwd, key):
        tries = 0
        while self.entries and tries < len(self.entries):
            k %= len(self.entries)
            e = self.entries[k]
            text = self._phrase(e, hero, fwd, k)
            if text is not None:
                self.selected = e["id"]
                self.log("SCAN key=%s id=%04x name=%s slot=%08x text=%s" % (key, e["id"], e["name"], e["slot"], text))
                self.speech.speak(text, True)
                return
            self.log("SCAN gone id=%04x name=%s" % (e["id"], e["name"]))
            del self.entries[k]
            tries += 1
        self.log("SCAN key=%s empty" % key)
        self.speech.speak("Рядом ничего нет", True)

    def handle(self, key):
        hero, fwd = self._hero()
        if key == "dump":
            self.dump(hero)
            return
        if key in ("cat_next", "cat_prev"):
            self.cat = (self.cat + (1 if key == "cat_next" else -1)) % len(CATEGORIES)
            self.selected = None
            self._rebuild(hero)
            text = "%s, %d" % (CATEGORIES[self.cat][1], len(self.entries))
            self.log("SCAN category %s" % text)
            self.speech.speak(text, True)
            return
        old = self.built_pos
        moved = old is None or math.dist(hero, old) > REFRESH_MOVE
        age = time.time() - self.built_at
        if moved or age > REFRESH_AGE or age < 0 or self._u32(HEAD) != self.head:
            self._rebuild(hero)
        ids = [e["id"] for e in self.entries]
        k = ids.index(self.selected) if self.selected in ids else None
        if key == "repeat":
            self._speak_at(0 if k is None else k, hero, fwd, key)
        elif key == "next":
            self._speak_at(0 if k is None else k + 1, hero, fwd, key)
        elif key == "prev":
            self._speak_at(0 if k is None else k - 1, hero, fwd, key)

    def selected_target(self):
        """(position reader, name) of the entry last spoken, for autowalk; None when nothing is selected."""
        e = next((e for e in self.entries if e["id"] == self.selected), None)
        if e is None:
            return None

        def where():
            live = self._live(e)
            return live[0] if live else None
        return where, e["kind"]

    def dump(self, hero):
        t = time.time()
        self._load_names()
        head, slots = self._walk()
        walk_ms = (time.time() - t) * 1000
        hx, hy, hz = hero
        lines = ["hero %.2f %.2f %.2f, head %08x, %d slots, walk %.1f ms, names %d" % (hx, hy, hz, head, len(slots), walk_ms, len(self.names))]
        rows = []
        for slot, nid, etype, (x, y, z), raw in slots:
            name = self.names.get(nid, "?")
            c = classify(name, etype)
            d = math.sqrt((x - hx) ** 2 + (y - hy) ** 2 + (z - hz) ** 2)
            s174, s178 = struct.unpack_from("<II", raw, 0x174)
            rows.append((d, "%08x id=%04x type=%02x d=%7.1f pos %8.2f %7.2f %8.2f s=%d,%d %s -> %s"
                         % (slot, nid, etype, d, x, y, z, s174, s178, name, c[0] if c else "skip")))
        rows.sort()
        lines += [r for _, r in rows]
        with open(DUMP_PATH, "w", encoding="utf-8") as f:
            f.write("\n".join(lines) + "\n")
        self.log("SCAN dump: %d slots, walk %.1f ms -> %s" % (len(slots), walk_ms, DUMP_PATH))
        self.speech.speak("Список записан, %d объектов" % len(slots), True)
