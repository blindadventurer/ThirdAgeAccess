"""Autowalk: steer the hero to the scanner's selected entry by holding the left-stick keys
(W A S D, PCSX2 Pad1 bindings) in the PCSX2 window.

The stick moves the hero relative to the camera; the camera's forward vector is read from
CAMERA_FWD (snapshots pos_0..5: it turned with the camera after a walk back). Screen right is
forward turned by -90 degrees (heading = atan2(x, z)).

Route: over the map of walked places (navmap.py) when one connects the hero and the target,
waypoint by waypoint; otherwise straight at the target. Walls: a step that does not move the
hero bends the heading by 45 degrees to one side (up to 135), free steps bend it back toward the
goal; when one side keeps failing the other side is tried. Everything walked is recorded.

It stops: on arrival (ARRIVE metres), when the game leaves free walking (battle, menu, message),
when the player presses any key, End again, STUCK_LIMIT blocked steps in a row, or NO_PROGRESS
seconds without getting closer.
"""

import ctypes
import math
import struct
import threading
import time

user32 = ctypes.windll.user32

HERO_POS = 0x003D0AB0
CAMERA_FWD = 0x003B5370     # camera forward x, y, z; its position follows at 0x003B5380
ARRIVE = 1.5
WAYPOINT = 1.2
QUIET = "~"                 # a result spoken without interrupting the game's message
TICK = 0.08                 # seconds between steering decisions
WINDOW = 0.4                # seconds over which walking is measured
BLOCKED = 0.25              # metres walked in a WINDOW below which the way is blocked
TRAIL = 3                   # ticks over which the walking direction is measured
KEEP = 35.0                 # degrees off the wanted heading that still count as on course
MIN_HOLD = 0.25             # seconds a new direction is held before it may change
STUCK_LIMIT = 16
NO_PROGRESS = 20.0
VK = {"up": ord("W"), "down": ord("S"), "left": ord("A"), "right": ord("D")}
OFFSET = {("up",): 0, ("up", "right"): -45, ("right",): -90, ("down", "right"): -135, ("down",): 180,
          ("down", "left"): 135, ("left",): 90, ("up", "left"): 45}


def wrap(a):
    return (a + 180) % 360 - 180


def metres(n):
    n = int(round(n))
    if n % 10 == 1 and n % 100 != 11:
        return "%d метр" % n
    if n % 10 in (2, 3, 4) and n % 100 not in (12, 13, 14):
        return "%d метра" % n
    return "%d метров" % n


class AutoWalk:
    def __init__(self, ee, speech, log, render_window, mode, navmap=None):
        self.ee = ee
        self.speech = speech
        self.log = log
        self.render_window = render_window      # () -> hwnd of PCSX2's display widget
        self.mode = mode                        # () -> "explore", "battle", ...
        self.navmap = navmap
        self.cancel = threading.Event()
        self.thread = None
        self.held = ()
        self.debug = False        # one log line per step (Claude's tests)

    def busy(self):
        return self.thread is not None and self.thread.is_alive()

    def stop(self, why):
        if self.busy():
            self.log("WALK stop requested: %s" % why)
            self.cancel.set()

    def start(self, target, name):
        """target: () -> (x, y, z) or None when the entry is gone."""
        if self.busy():
            self.stop("End again")
            return
        self.cancel.clear()
        self.thread = threading.Thread(target=self._run, args=(target, name), name="autowalk", daemon=True)
        self.thread.start()

    # --- game access ---------------------------------------------------------------------------
    def _pos(self):
        return struct.unpack("<3f", self.ee.read(HERO_POS, 12))

    def _camera(self):
        fx, _, fz = struct.unpack("<3f", self.ee.read(CAMERA_FWD, 12))
        if not (math.isfinite(fx) and math.isfinite(fz)) or math.hypot(fx, fz) < 0.2:
            return None
        return math.degrees(math.atan2(fx, fz))

    def _english(self):
        """PCSX2 binds W A S D by the character they type: with the Russian layout they do nothing
        (dev test 2026-10-30, autowalk never moved). Ask the display widget for US English."""
        hwnd = self.render_window()
        tid = user32.GetWindowThreadProcessId(hwnd, None)
        if user32.GetKeyboardLayout(tid) & 0xFFFF != 0x0409:
            user32.LoadKeyboardLayoutW.restype = ctypes.c_void_p
            hkl = user32.LoadKeyboardLayoutW("00000409", 0)
            user32.PostMessageW(hwnd, 0x0050, 0, ctypes.c_void_p(hkl))    # WM_INPUTLANGCHANGEREQUEST
            time.sleep(0.3)
            self.log("WALK keyboard layout set to US English")

    def _keys(self, keys, down):
        hwnd = self.render_window()
        for k in keys:
            vk = VK[k]
            scan = user32.MapVirtualKeyW(vk, 0)
            user32.PostMessageW(hwnd, 0x0100 if down else 0x0101, vk,
                                1 | (scan << 16) | (0 if down else 3 << 30))

    def _release(self):
        self._keys(self.held, False)
        self.held = ()

    def _step(self, keys, seconds):
        """Hold keys for seconds; keys already held stay down, so the hero walks without
        stopping between steps (player test 2026-10-30: release after every step made him stutter)."""
        self._keys([k for k in self.held if k not in keys], False)
        self._keys([k for k in keys if k not in self.held], True)
        self.held = tuple(keys)
        self.cancel.wait(seconds)

    # --- walking -------------------------------------------------------------------------------
    def _run(self, target, name):
        try:
            self._english()
            goal = target()
            route = None
            if goal is not None and self.navmap:
                route = self.navmap.route(self._pos(), goal)
            if route:
                self.speech.speak("Иду по известному пути: " + name, True)
                self.log("WALK start to %s along %d waypoints" % (name, len(route)))
            else:
                self.speech.speak("Иду: " + name, True)
                self.log("WALK start to %s straight" % name)
            try:
                result = self._walk(target, route or [])
            finally:
                self._release()
        except OSError as e:
            result = "ошибка чтения памяти"
            self.log("WALK read failed: %r" % (e,))
        self.log("WALK end: %s" % result)
        if result.startswith(QUIET):
            self.speech.speak(result[len(QUIET):], False)
        else:
            self.speech.speak(result, True)
        if self.navmap:
            self.navmap.save()

    def _walk(self, target, waypoints):
        """Steer every TICK seconds with the camera read just before (the camera follows the hero and
        can swing 160 degrees in a quarter second: dev test 2026-10-30, 0.25 s steps walked in
        circles near Chest_033). Keys stay held while the direction does not change. A wall is a
        WINDOW of time with less than BLOCKED metres walked."""
        learned = None          # camera heading learned from movement, when the memory one is missing
        detour, side = 0.0, 1
        stuck = side_fails = 0
        start = time.time()
        best, best_at = None, time.time()
        waypoints = list(waypoints)
        win_pos, win_at = self._pos(), time.time()
        combo, combo_at = None, 0.0
        trail = [(win_pos[0], win_pos[2])]      # recent positions, one per tick
        while not self.cancel.is_set():
            m = self.mode()
            if m == "message":       # spoken after the message, not over it (the menu reader reads it)
                x, _, z = self._pos()
                goal = target()
                if goal is not None and math.hypot(goal[0] - x, goal[2] - z) < 5:
                    return QUIET + "Почти пришли"
                return QUIET + "Пауза: сообщение. Потом нажмите End"
            if m != "explore":
                return "Ходьба прервана"
            goal = target()
            if goal is None:
                return "Цель пропала"
            x, y, z = self._pos()
            d_goal = math.hypot(goal[0] - x, goal[2] - z)
            if d_goal < ARRIVE:
                return "Пришли"
            # the next point to head for: drop waypoints reached, or farther from the goal than the hero is
            while waypoints and (math.hypot(waypoints[0][0] - x, waypoints[0][2] - z) < WAYPOINT
                                 or d_goal < math.hypot(goal[0] - waypoints[0][0], goal[2] - waypoints[0][2]) - 0.5
                                 and len(waypoints) == 1):
                waypoints.pop(0)
            aim = waypoints[0] if waypoints else goal
            dx, dz = aim[0] - x, aim[2] - z
            if best is None or d_goal < best - 0.5:
                best, best_at = d_goal, time.time()
            elif time.time() - best_at > NO_PROGRESS + 2 * len(waypoints):
                return "Не могу пройти, осталось " + metres(d_goal) + ". Ctrl+End, телепорт"
            if time.time() - start > 300:
                return "Слишком долго, остановка"
            # a wall: too little walked in the last WINDOW seconds
            if time.time() - win_at >= WINDOW:
                moved = math.hypot(x - win_pos[0], z - win_pos[2])
                if moved >= BLOCKED:
                    heading = math.degrees(math.atan2(x - win_pos[0], z - win_pos[2]))
                    if combo:
                        learned = wrap(heading - OFFSET[combo])
                    stuck = 0
                    detour -= math.copysign(min(15.0, abs(detour)), detour)    # bend back toward the aim
                    if detour == 0:
                        side_fails = 0
                else:
                    stuck += 1
                    if abs(detour) >= 135:
                        side, detour = -side, 0.0             # this side keeps failing: try the other
                        side_fails += 1
                    else:
                        detour += 45 * side
                    if stuck >= STUCK_LIMIT or side_fails >= 4:
                        return "Застрял, осталось " + metres(d_goal) + ". Ctrl+End, телепорт"
                if self.debug:
                    self.log("WALK at %.1f %.1f aim %.1f %.1f (%d left) moved %.2f detour %.0f %s"
                             % (x, z, aim[0], aim[2], len(waypoints), moved, detour, "+".join(combo or ())))
                win_pos, win_at = (x, y, z), time.time()
            want = math.degrees(math.atan2(dx, dz)) + detour
            # keep the held keys while the hero really walks toward want: fixed cameras swap at
            # invisible lines (dev test 2026-10-30 at -211, -174.8: the camera heading jumped from
            # -123 to 23 while W was held, and the game kept him walking the same way); re-reading
            # the camera there and changing keys walked him back over the line, again and again.
            hx, hz = trail[0]
            walked = math.hypot(x - hx, z - hz)
            on_course = walked >= 0.12 and abs(wrap(math.degrees(math.atan2(x - hx, z - hz)) - want)) <= KEEP
            if combo is None or (not on_course and time.time() - combo_at >= MIN_HOLD):
                cam = self._camera()
                if cam is None:
                    cam = learned
                new = ("up",) if cam is None else min(OFFSET, key=lambda c: abs(wrap(cam + OFFSET[c] - want)))
                if new != combo:
                    combo, combo_at = new, time.time()
            self._step(combo, TICK)
            trail = (trail + [(x, z)])[-TRAIL:]
            if self.navmap:
                self.navmap.record(self._pos())
        return "Ходьба остановлена"
