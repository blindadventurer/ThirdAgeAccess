"""Third Age Access companion: starts PCSX2 with the game and reads its memory from outside.

Started by the project shortcut through pythonw.exe (no console window, so the
screen reader keeps the focus on the game). It:

- starts PCSX2 (pcsx2\\pcsx2-qt.exe, portable) in batch mode with the ISO from
  settings.json: the game boots at once and PCSX2 quits when its window closes;
- connects to PCSX2's PINE server (127.0.0.1:28011, EnablePINE in pcsx2\\inis\\PCSX2.ini);
- checks the running game is SLES-52801 and its boot code is the one we know,
  writes the PROBE line to companion.log and speaks one sentence through Prism;
- switches the PCSX2 window to the US English keyboard layout (PCSX2 binds letter keys by
  the character they type: with the Russian layout K, L, I, J never press Cross, Circle,
  Triangle, Square);
- speaks the selected item of the game's menus (menus.py);
- the scanner (scanner.py) on PageDown, PageUp, Home and End while PCSX2 has the focus (keys.py);
- battle speech (battle.py): targets, enemy actions, damage, after-battle screens; Delete = party;
- autowalk (autowalk.py): End walks to the scanner's entry, End again or any key stops it; the map
  of walked places (navmap.py, companion/maps) gives it routes;
- teleport (teleport.py): Ctrl+End puts the hero next to the scanner's entry, Ctrl+Home back.
  (guide.py, camera turning and beacon, is no longer used: player's choice 2026-10-30.)
- exits when PCSX2 exits.

Switches for Claude's self-tests: --silent (log instead of speaking),
--quit-after-probe (close PCSX2 once the probe line is written),
--settings=FILE (another settings.json, e.g. the muted dev copy in tools/pcsx2_dev).
"""

import ctypes
import hashlib
import json
import os
import queue
import struct
import subprocess
import sys
import threading
import time
from ctypes import wintypes

import autowalk
import battle
import keys
import navmap
import menus
import pine
import ram
import scanner
import teleport

BUILD = "20261030-play-5"
GAME_ID = "SLES-52801"
# Boot code at the ELF entry 0x00110008 (SLES_528.01 file offset 0x1008): lui v0,0x3a; lui v1,0x45.
ENTRY = 0x00110008
ENTRY_WORDS = (0x3C02003A, 0x3C030045)

HERE = os.path.dirname(os.path.abspath(__file__))
PROJECT = os.path.dirname(HERE)
LOG_PATH = os.path.join(HERE, "companion.log")
SETTINGS_PATH = next((a.split("=", 1)[1] for a in sys.argv if a.startswith("--settings=")),
                     os.path.join(HERE, "settings.json"))

SILENT = "--silent" in sys.argv
QUIT_AFTER_PROBE = "--quit-after-probe" in sys.argv

_log_lock = threading.Lock()


def log(msg):
    line = time.strftime("%Y-%m-%d %H:%M:%S") + " [" + BUILD + "] " + msg
    with _log_lock:
        with open(LOG_PATH, "a", encoding="utf-8") as f:
            f.write(line + "\n")


_user32 = ctypes.windll.user32
_kernel32 = ctypes.windll.kernel32
_WNDENUM = ctypes.WINFUNCTYPE(ctypes.c_bool, wintypes.HWND, wintypes.LPARAM)


def has_window(pid):
    """True when the process shows a visible window with a title."""
    found = []

    def check(hwnd, _):
        owner = wintypes.DWORD()
        _user32.GetWindowThreadProcessId(hwnd, ctypes.byref(owner))
        if owner.value == pid and _user32.IsWindowVisible(hwnd) and _user32.GetWindowTextLengthW(hwnd):
            found.append(hwnd)
            return False
        return True
    _user32.EnumWindows(_WNDENUM(check), 0)
    return bool(found)


def running_copies(exe):
    """Pids of running processes started from this exe file."""
    want = os.path.normcase(os.path.abspath(exe))
    pids = (wintypes.DWORD * 4096)()
    size = wintypes.DWORD()
    ctypes.windll.psapi.EnumProcesses(pids, ctypes.sizeof(pids), ctypes.byref(size))
    out = []
    for pid in pids[:size.value // ctypes.sizeof(wintypes.DWORD)]:
        handle = _kernel32.OpenProcess(0x1000, False, pid)   # PROCESS_QUERY_LIMITED_INFORMATION
        if not handle:
            continue
        buf = ctypes.create_unicode_buffer(1024)
        n = wintypes.DWORD(1024)
        if _kernel32.QueryFullProcessImageNameW(handle, 0, buf, ctypes.byref(n)) \
                and os.path.normcase(buf.value) == want:
            out.append(pid)
        _kernel32.CloseHandle(handle)
    return out


def windows_of(pid):
    found = []

    def check(hwnd, _):
        owner = wintypes.DWORD()
        _user32.GetWindowThreadProcessId(hwnd, ctypes.byref(owner))
        if owner.value == pid:
            found.append(hwnd)
        return True
    _user32.EnumWindows(_WNDENUM(check), 0)
    return found


def english_layout(pid):
    """Ask every window of PCSX2 to use the US English layout (dev test 2026-10-30: with the
    Russian layout 0x0419 the K key never pressed Cross; after this request it did)."""
    _user32.LoadKeyboardLayoutW.restype = ctypes.c_void_p
    hkl = _user32.LoadKeyboardLayoutW("00000409", 0)
    hwnds = windows_of(pid)
    for hwnd in hwnds:
        _user32.PostMessageW(hwnd, 0x0050, 0, ctypes.c_void_p(hkl))   # WM_INPUTLANGCHANGEREQUEST
    time.sleep(0.5)
    layouts = {"%04x" % (_user32.GetKeyboardLayout(_user32.GetWindowThreadProcessId(h, None)) & 0xFFFF) for h in hwnds}
    log("keyboard layout request sent to %d windows; layouts now %s" % (len(hwnds), sorted(layouts)))


def end_process(pid):
    handle = _kernel32.OpenProcess(0x0001, False, pid)   # PROCESS_TERMINATE
    if handle:
        _kernel32.TerminateProcess(handle, 1)
        _kernel32.CloseHandle(handle)


def build_stamp():
    h = hashlib.sha1()
    for name in sorted(os.listdir(HERE)):
        if name.endswith((".py", ".pyw")):
            with open(os.path.join(HERE, name), "rb") as f:
                h.update(name.encode() + f.read())
    return h.hexdigest()[:12]


class SpeechService:
    """The only place that calls Prism. One thread owns the backend; speak() only queues."""

    def __init__(self):
        self._queue = queue.Queue()
        self._thread = threading.Thread(target=self._run, name="speech", daemon=True)
        self._thread.start()

    def speak(self, text, interrupt):
        if text:
            self._queue.put((text, interrupt))

    def _run(self):
        backend = None
        if not SILENT:
            try:
                import prism
                from prism.core import ffi, lib

                version = ffi.string(lib.prism_version_string()).decode("utf-8")
                ctx = prism.Context()
                backend = ctx.acquire_best()
                log("prism %s, backend %s" % (version, backend.name))
            except Exception as e:  # no backend: stay silent but keep logging
                log("prism start failed: %r" % (e,))
        while True:
            text, interrupt = self._queue.get()
            if backend is None:
                log("SPEAK (%s) interrupt=%s text=%s" % ("silent" if SILENT else "no backend", interrupt, text))
                continue
            try:
                backend.output(text, interrupt)
                result = "ok"
            except Exception as e:
                result = "error %r" % (e,)
            log("SPEAK interrupt=%s result=%s text=%s" % (interrupt, result, text))


def connect_pine(slot, proc, seconds):
    deadline = time.time() + seconds
    last = None
    while time.time() < deadline and proc.poll() is None:
        try:
            return pine.Pine(slot)
        except OSError as e:
            last = e
            time.sleep(0.5)
    log("PINE connect failed after %d s: %r" % (seconds, last))
    return None


def probe(pn, speech, exe, pid):
    log("PINE connected: %s" % pn.version())
    game_id = ""
    deadline = time.time() + 120
    while time.time() < deadline:
        try:
            game_id = pn.game_id()
            if game_id and pn.status() == "running":
                break
        except pine.PineError:
            pass
        time.sleep(0.5)
    if not game_id:
        log("game did not boot within 120 s")
        return None
    # The disc ID is known before the game's program is loaded (fast boot): RAM at the entry
    # point reads 0 for a moment (self-test 2026-10-30 01:48:36), so wait for the boot code.
    words = None
    deadline = time.time() + 60
    while time.time() < deadline:
        try:
            words = pn.read_words([ENTRY, ENTRY + 4])
            if tuple(words) == ENTRY_WORDS:
                break
        except pine.PineError as e:
            log("PINE memory read failed: %s" % e)
        time.sleep(0.25)
    known = game_id == GAME_ID and words is not None and tuple(words) == ENTRY_WORDS
    log("PROBE loaded: python %d-bit, exe=%s, game id=%s version=%s title=%s uuid=%s, entry %08x = %s, known=%s, stamp=%s"
        % (struct.calcsize("P") * 8, exe, game_id, pn.game_version(), pn.title(), pn.game_uuid(), ENTRY,
           " ".join("%08x" % w for w in words) if words else "?", known, build_stamp()))
    if not known:
        speech.speak("Мод доступности: это не та игра или не та версия, мод выключен.", True)
        return None
    # Second channel: the same words straight from PCSX2's memory through the exported EEmem.
    try:
        ee = ram.EERam(pid, exe)
        direct = (ee.read32(ENTRY), ee.read32(ENTRY + 4))
        t0 = time.perf_counter()
        ee.snapshot()
        ms = (time.perf_counter() - t0) * 1000
        log("EEmem at %016x: entry %08x %08x, match=%s; 32 MB snapshot in %.0f ms"
            % (ee.base, direct[0], direct[1], direct == ENTRY_WORDS, ms))
    except Exception as e:
        log("EEmem read failed: %r" % (e,))
        ee = None
    speech.speak("Третья эпоха: мод доступности загружен.", True)
    return ee


def render_window(pid):
    """PCSX2's display widget: the largest visible child of its main window (key presses posted
    there reach the pad bindings, tools/dev.py 2026-10-30)."""
    best = (0, None)
    r = wintypes.RECT()
    for hwnd in windows_of(pid):
        if not _user32.IsWindowVisible(hwnd):
            continue
        _user32.GetClientRect(hwnd, ctypes.byref(r))
        best = max(best, (r.right * r.bottom, hwnd))
        kids = []

        @ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
        def add(h, _):
            kids.append(h)
            return True

        _user32.EnumChildWindows(hwnd, add, 0)
        for h in kids:
            if _user32.IsWindowVisible(h):
                _user32.GetClientRect(h, ctypes.byref(r))
                best = max(best, (r.right * r.bottom, h))
    return best[1]


def record_walks(ee, scan, nav, alive, log):
    """Feed the map of walked places with the hero's position while walking freely."""
    level_checked = 0.0
    while alive():
        try:
            if battle.mode(ee) == "explore":
                if time.time() - level_checked > 5:
                    level = scan.level_key()
                    if level:
                        nav.use_level(level)
                    level_checked = time.time()
                nav.record(struct.unpack("<3f", ee.read(autowalk.HERO_POS, 12)))
            else:
                nav.forget_position()
        except OSError as e:
            log("NAV read failed: %r" % (e,))
            time.sleep(1)
        time.sleep(0.25)
    nav.save()


def on_key(action, ee, scan, fight, walker, speech, log, porter=None):
    """The mod's keys by game mode: the scanner while walking, enemies and target in battle,
    the party everywhere (Delete), the dump everywhere (F12); End walks to the scanner's entry,
    Ctrl+End teleports there, Ctrl+Home goes back. Nothing here may take long (keys.py)."""
    m = battle.mode(ee)
    log("KEY %s in %s" % (action, m))
    if action in ("walk", "teleport", "back"):
        if walker.busy():
            walker.stop(action)
            if action == "walk":
                return
        if m not in ("explore", "message"):
            speech.speak("Сейчас недоступно", True)
        elif action == "back":
            if porter is not None:
                threading.Thread(target=porter.undo, name="teleport", daemon=True).start()
        else:
            target = scan.selected_target()
            if target is None:
                speech.speak("Сначала выберите объект сканером", True)
            elif action == "walk":
                walker.start(*target)
            elif porter is not None:
                threading.Thread(target=porter.go, args=target, name="teleport", daemon=True).start()
        return
    walker.stop("key " + action)
    if action == "status":
        fight.party_status()
    elif action == "dump":
        scan.handle("dump")
    elif action in ("cat_next", "cat_prev"):
        if m in ("explore", "message"):
            scan.handle(action)
        else:
            speech.speak("Сейчас недоступно", True)
    elif m == "battle":
        if action == "repeat":
            fight.repeat_target()
        else:
            fight.enemy_key(1 if action == "next" else -1)
    elif m in ("explore", "message"):
        scan.handle(action)
    else:
        speech.speak("Сейчас недоступно", True)


def main():
    log("companion start, argv=%s" % (sys.argv[1:],))
    with open(SETTINGS_PATH, encoding="utf-8") as f:
        settings = json.load(f)
    exe = os.path.join(PROJECT, settings["pcsx2"])
    iso = settings["iso"]
    speech = SpeechService()
    if not os.path.exists(iso):
        log("ISO missing: %s" % iso)
        speech.speak("Не найден образ игры. Путь записан в журнале мода.", True)
        time.sleep(3)
        return
    # A PCSX2 left from an earlier run: with a window it is the player's running game (a
    # second copy would fight it for the PINE port), without one it is a hung copy.
    for pid in running_copies(exe):
        if has_window(pid):
            log("PCSX2 pid %d already runs with a window; this start stops" % pid)
            speech.speak("Игра уже запущена.", True)
            time.sleep(2)
            return
        log("PCSX2 pid %d runs with no window; ending it" % pid)
        end_process(pid)
        time.sleep(1)
    proc = subprocess.Popen([exe, "-batch", "-fastboot", "--", iso], cwd=os.path.dirname(exe))
    log("started PCSX2 pid %d" % proc.pid)
    pn = connect_pine(settings["pine_slot"], proc, 60)
    ee = None
    if pn:
        try:
            ee = probe(pn, speech, exe, proc.pid)
        except Exception as e:
            log("probe failed: %r" % (e,))
    if ee:
        english_layout(proc.pid)
        reader = menus.MenuReader(ee, speech, log)
        threading.Thread(target=reader.run, args=(lambda: proc.poll() is None,), name="menus", daemon=True).start()
        log("menu reader started")
        scan = scanner.Scanner(ee, speech, log)
        fight = battle.BattleReader(ee, speech, log)
        threading.Thread(target=fight.run, args=(lambda: proc.poll() is None,), name="battle", daemon=True).start()
        nav = navmap.NavMap(log)
        threading.Thread(target=record_walks, args=(ee, scan, nav, lambda: proc.poll() is None, log), name="navmap", daemon=True).start()
        walker = autowalk.AutoWalk(ee, speech, log, lambda: render_window(proc.pid), lambda: battle.mode(ee), nav)
        porter = teleport.Teleport(ee, speech, log, walker)
        keys.KeyHook(proc.pid, lambda action: on_key(action, ee, scan, fight, walker, speech, log, porter), log,
                     observer=lambda vk: walker.stop("player key %02x" % vk))
    if QUIT_AFTER_PROBE:
        time.sleep(1)
        proc.terminate()
    proc.wait()
    if pn:
        pn.close()
    if ee:
        nav.save()
    log("PCSX2 exited with code %s; companion stops" % proc.returncode)
    time.sleep(0.5)


if __name__ == "__main__":
    try:
        main()
    except Exception:
        import traceback

        log("companion crashed:\n" + traceback.format_exc())
        raise
