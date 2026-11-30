"""Navigation help for walking by hand (the way The Last of Us helps): turn the camera toward the
scanner's selected entry, a stereo beacon that says where it is, and a bump sound when the hero
pushes against a wall.

- Camera: the right-stick keys turn the camera around the hero without moving him (dev test
  2026-10-30: H turns the heading up by about 140 degrees a second, F down, T and G do nothing to
  the heading). After the turn, the stick's up (W) walks straight at the target.
- Beacon: a short tone every BEAT seconds or faster when near; panned left or right by the
  target's direction from the camera; high pitch when it is ahead, middle at the side, low behind.
  It stops by itself with a chime within ARRIVE metres.
- Bump: while W, A, S or D is held (keyboard only: the pad cannot be seen) and the hero has not
  moved for BUMP_AFTER seconds, a low thud plays, at most once a second.
Sounds are generated once into companion\\sounds and played with winsound (async, one at a time).
"""

import ctypes
import math
import os
import struct
import threading
import time
import wave
import winsound

user32 = ctypes.windll.user32

HERO_POS = 0x003D0AB0
CAMERA_FWD = 0x003B5370
SOUNDS = os.path.join(os.path.dirname(os.path.abspath(__file__)), "sounds")
RATE = 22050
PANS = 9                       # beacon pan steps from full left to full right
ARRIVE = 2.0
BUMP_AFTER = 0.5
LOOK_AHEAD = 6.0               # metres: the road point the camera and the beacon aim at
TURN_KEYS = {1: ord("H"), -1: ord("F")}
MOVE_KEYS = (0x57, 0x41, 0x53, 0x44)   # W A S D


def wrap(a):
    return (a + 180) % 360 - 180


def _tone(path, freq, ms, pan, volume=0.5, sweep=0.0, noise=False):
    n = int(RATE * ms / 1000)
    left = math.cos((pan + 1) * math.pi / 4)
    right = math.sin((pan + 1) * math.pi / 4)
    frames = bytearray()
    seed = 12345
    for i in range(n):
        t = i / RATE
        env = min(1.0, i / (RATE * 0.005)) * min(1.0, (n - i) / (RATE * 0.02))
        f = freq * (1 + sweep * i / n)
        if noise:
            seed = (seed * 1103515245 + 12345) & 0x7FFFFFFF
            s = ((seed >> 8) / (1 << 22) - 1.0) * 0.6 + math.sin(2 * math.pi * f * t) * 0.4
        else:
            s = math.sin(2 * math.pi * f * t)
        v = s * env * volume
        frames += struct.pack("<hh", int(v * left * 32767), int(v * right * 32767))
    with wave.open(path, "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(bytes(frames))


def make_sounds():
    os.makedirs(SOUNDS, exist_ok=True)
    for pitch, freq in (("ahead", 880), ("side", 660), ("behind", 440)):
        for k in range(PANS):
            p = os.path.join(SOUNDS, "beacon_%s_%d.wav" % (pitch, k))
            if not os.path.exists(p):
                _tone(p, freq, 70, -1 + 2 * k / (PANS - 1))
    extra = {"arrive.wav": (660, 260, 0.0, 0.5, False), "bump.wav": (110, 90, 0.0, 0.7, True),
             "turned.wav": (990, 60, 0.0, 0.4, False)}
    for name, (freq, ms, pan, vol, noise) in extra.items():
        p = os.path.join(SOUNDS, name)
        if not os.path.exists(p):
            _tone(p, freq, ms, pan, vol, sweep=0.5 if name == "arrive.wav" else 0.0, noise=noise)


def play(name):
    winsound.PlaySound(os.path.join(SOUNDS, name), winsound.SND_FILENAME | winsound.SND_ASYNC | winsound.SND_NODEFAULT)


class Guide:
    def __init__(self, ee, speech, log, render_window, mode, focused, target, navmap=None):
        """target: () -> (position reader, name) of the scanner's selected entry, or None.
        navmap: the map of walked places; when it knows a road toward the target, the camera and
        the beacon point at the next point of that road instead of straight at the target."""
        self.ee = ee
        self.speech = speech
        self.log = log
        self.render_window = render_window
        self.mode = mode
        self.focused = focused
        self.target = target
        self.navmap = navmap
        self.beacon = False
        self.turning = False
        make_sounds()
        threading.Thread(target=self._beacon_loop, name="beacon", daemon=True).start()
        threading.Thread(target=self._bump_loop, name="bump", daemon=True).start()

    # --- memory --------------------------------------------------------------------------------
    def _hero(self):
        return struct.unpack("<3f", self.ee.read(HERO_POS, 12))

    def _camera(self):
        fx, _, fz = struct.unpack("<3f", self.ee.read(CAMERA_FWD, 12))
        if not (math.isfinite(fx) and math.isfinite(fz)) or math.hypot(fx, fz) < 0.2:
            return None
        return math.degrees(math.atan2(fx, fz))

    def _relative(self, pos):
        """(angle of the target from the camera's forward, -180..180, + = right; flat distance)."""
        x, _, z = self._hero()
        cam = self._camera()
        bearing = math.degrees(math.atan2(pos[0] - x, pos[2] - z))
        d = math.hypot(pos[0] - x, pos[2] - z)
        if cam is None:
            return None, d
        return -wrap(bearing - cam), d       # heading grows to the left: right of the camera is -90

    def _aim(self, goal):
        """(point to head for, True when it is a road point): the first point of the known road
        toward the goal that is LOOK_AHEAD metres away or more, else the goal itself."""
        if self.navmap is None:
            return goal, False
        hero = self._hero()
        route = self.navmap.route(hero, goal)
        if not route:
            return goal, False
        for p in route:
            if math.hypot(p[0] - hero[0], p[2] - hero[2]) >= LOOK_AHEAD:
                return p, True
        return goal, False

    # --- turning the camera -------------------------------------------------------------------
    def face(self):
        t = self.target()
        if t is None:
            self.speech.speak("Сначала выберите объект сканером", True)
            return
        where, name = t
        pos = where()
        if pos is None:
            self.speech.speak("Цель пропала", True)
            return
        goal = pos
        pos, road = self._aim(goal)
        hwnd = self.render_window()
        self.turning = True
        try:
            for _ in range(20):
                rel, d = self._relative(pos)
                if rel is None:
                    break
                if abs(rel) < 6:
                    break
                key = TURN_KEYS[-1 if rel > 0 else 1]   # target to the right: turn the heading down (F)
                hold = max(0.04, min(0.35, abs(rel) / 160.0))
                scan = user32.MapVirtualKeyW(key, 0)
                user32.PostMessageW(hwnd, 0x0100, key, 1 | (scan << 16))
                time.sleep(hold)
                user32.PostMessageW(hwnd, 0x0101, key, 1 | (scan << 16) | (3 << 30))
                time.sleep(0.25)
            rel, d = self._relative(pos)
        finally:
            self.turning = False
        total = math.hypot(goal[0] - self._hero()[0], goal[2] - self._hero()[2])
        self.log("GUIDE face %s%s: %s off, %.1f m" % (name, " via road" if road else "", "?" if rel is None else "%.0f" % rel, d))
        play("turned.wav")
        if road:
            self.speech.speak("Дорога к цели впереди. %s, %s" % (name, _metres(total)), True)
        else:
            self.speech.speak("%s впереди, %s" % (name, _metres(total)), True)

    # --- beacon --------------------------------------------------------------------------------
    def toggle_beacon(self):
        self.beacon = not self.beacon
        self.log("GUIDE beacon %s" % ("on" if self.beacon else "off"))
        self.speech.speak("Маяк включён" if self.beacon else "Маяк выключен", True)

    def _beacon_loop(self):
        while True:
            beat = 1.0
            try:
                if self.beacon and not self.turning and self.mode() == "explore":
                    t = self.target()
                    pos = t[0]() if t else None
                    if pos is not None:
                        _, d = self._relative(pos)
                        aim, _ = self._aim(pos) if d >= ARRIVE else (pos, False)
                        rel, _ = self._relative(aim)
                        if d < ARRIVE:
                            play("arrive.wav")
                            self.beacon = False
                            self.speech.speak("Цель рядом, маяк выключен", False)
                            self.log("GUIDE beacon arrived")
                        elif rel is not None:
                            a = abs(rel)
                            pitch = "ahead" if a < 25 else "side" if a < 100 else "behind"
                            pan = math.sin(math.radians(max(-90, min(90, rel))))
                            play("beacon_%s_%d.wav" % (pitch, round((pan + 1) / 2 * (PANS - 1))))
                            beat = max(0.25, min(1.2, 0.25 + d / 60.0))
            except OSError:
                beat = 1.0
            time.sleep(beat)

    # --- bump ----------------------------------------------------------------------------------
    def _bump_loop(self):
        held_since, start_pos, last_bump = None, None, 0.0
        while True:
            time.sleep(0.1)
            try:
                held = self.focused() and any(user32.GetAsyncKeyState(k) & 0x8000 for k in MOVE_KEYS)
                if not held or self.mode() != "explore":
                    held_since = None
                    continue
                pos = self._hero()
                if held_since is None or math.dist(pos, start_pos) > 0.15:
                    held_since, start_pos = time.time(), pos
                    continue
                if time.time() - held_since > BUMP_AFTER and time.time() - last_bump > 1.0:
                    play("bump.wav")
                    last_bump = time.time()
                    self.log("GUIDE bump at %.1f %.1f %.1f" % pos)
            except OSError:
                time.sleep(1)


def _metres(n):
    n = int(round(n))
    if n % 10 == 1 and n % 100 != 11:
        return "%d метр" % n
    if n % 10 in (2, 3, 4) and n % 100 not in (12, 13, 14):
        return "%d метра" % n
    return "%d метров" % n
