"""Teleport: put the hero next to the scanner's selected entry by writing his position into RAM.

Proven on the dev copy 2026-10-30 (savestate 8, tools\\tele.py): of the ten copies of the hero's
position (x, y, z floats), 0x004C0D00 is the one the game reads back; writing it moved the other
copies (0x003D0AB0, the transform node, ...) on the next frame. Writing any other copy alone was
undone. After the write the game behaves as if he walked there: the chest tip came up, W and S
walked from the new place, and Cross opened Chest_054 once the hero faced it.

The hero is placed NEAR metres short of the target on the side he came from, half a metre above
it so he settles on the ground, then a short push of the stick toward the target turns him to face
it (the Cross prompt over the chest appeared after it). If he falls (FALL metres below the place)
or the game moves him far away, he is put back where he was. Ctrl+Home puts him back by hand.
"""

import math
import struct
import time

import autowalk

HERO_SOURCE = 0x004C0D00     # the position the game reads back (dev copy 2026-10-30)
HERO_POS = 0x003D0AB0        # a copy, read everywhere else in the mod
CAMERA_FWD = 0x003B5370
NEAR = 1.3
LIFT = 0.5
FALL = 6.0


class Teleport:
    def __init__(self, ee, speech, log, walker):
        self.ee = ee
        self.speech = speech
        self.log = log
        self.walker = walker      # its key posting (layout check, W A S D to the display widget)
        self.back = None          # where the hero stood before the last teleport

    def _pos(self):
        return struct.unpack("<3f", self.ee.read(HERO_POS, 12))

    def _put(self, p):
        self.ee.write(HERO_SOURCE, struct.pack("<3f", *p))

    def go(self, target, name):
        """target: () -> (x, y, z) or None."""
        goal = target()
        if goal is None:
            self.speech.speak("Цель пропала", True)
            return
        start = self._pos()
        gx, gy, gz = goal
        d = math.hypot(start[0] - gx, start[2] - gz)
        if d < NEAR + 0.5:
            self.speech.speak("Цель уже рядом", True)
            return
        ux, uz = (start[0] - gx) / d, (start[2] - gz) / d
        place = (gx + ux * NEAR, gy + LIFT, gz + uz * NEAR)
        self._put(place)
        time.sleep(1.2)
        now = self._pos()
        bad = not all(math.isfinite(v) for v in now) or now[1] < place[1] - FALL \
            or math.hypot(now[0] - place[0], now[2] - place[2]) > 4
        self.log("TELEPORT %s from %.1f %.1f %.1f to %.1f %.1f %.1f, now %.1f %.1f %.1f%s"
                 % ((name,) + start + place + now + (", put back" if bad else "",)))
        if bad:
            self._put(start)
            self.speech.speak("Телепорт не удался, вернул на место", True)
            return
        self.back = start
        self._face(goal)
        self.speech.speak("Телепорт: %s рядом" % name, True)

    def _face(self, goal):
        """A short push of the stick toward the goal turns the hero to face it."""
        fx, _, fz = struct.unpack("<3f", self.ee.read(CAMERA_FWD, 12))
        if not (math.isfinite(fx) and math.isfinite(fz)) or math.hypot(fx, fz) < 0.2:
            return
        x, _, z = self._pos()
        cam = math.degrees(math.atan2(fx, fz))
        want = math.degrees(math.atan2(goal[0] - x, goal[2] - z))
        combo = min(autowalk.OFFSET, key=lambda c: abs(autowalk.wrap(cam + autowalk.OFFSET[c] - want)))
        self.walker._english()
        self.walker._keys(combo, True)
        time.sleep(0.15)
        self.walker._keys(combo, False)

    def undo(self):
        if self.back is None:
            self.speech.speak("Возвращаться некуда", True)
            return
        self._put(self.back)
        self.log("TELEPORT back to %.1f %.1f %.1f" % self.back)
        self.back = None
        self.speech.speak("Вернул на прежнее место", True)
