"""livetest.py KEY|waitN|@ACTION ...: the companion's menu and battle readers against the dev copy,
speech printed with a time stamp; @next/@prev/@repeat/@status call the key dispatcher."""
import os, sys, time, threading
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(HERE), "companion"))
import importlib.util
import menus, battle, scanner, autowalk, navmap, teleport, snap, dev, struct
spec = importlib.util.spec_from_file_location("launch", os.path.join(os.path.dirname(HERE), "companion", "launch.pyw"))
t0 = time.time()
class Say:
    def speak(self, text, interrupt):
        print("%6.2f SAY%s %s" % (time.time() - t0, "!" if interrupt else " ", text), flush=True)
def log(m):
    if m.startswith(("MODE", "KEY", "SCAN key", "SCAN cat", "MENU", "BATTLE", "WALK", "NAV", "TELEPORT")): print("%6.2f LOG %s" % (time.time() - t0, m), flush=True)
ee = snap.ee(); say = Say()
mr = menus.MenuReader(ee, say, log, baseline=True); br = battle.BattleReader(ee, say, log); sc = scanner.Scanner(ee, say, log)
nav = navmap.NavMap(log)
wk = autowalk.AutoWalk(ee, say, log, lambda: dev.render_window(dev.pid()), lambda: battle.mode(ee), nav)
gd = teleport.Teleport(ee, say, log, wk)
wk.debug = '--debug' in sys.argv
sys.argv = [a for a in sys.argv if a != '--debug']
alive = [True]
threading.Thread(target=mr.run, args=(lambda: alive[0],), daemon=True).start()
threading.Thread(target=br.run, args=(lambda: alive[0],), daemon=True).start()
src = open(os.path.join(os.path.dirname(HERE), "companion", "launch.pyw"), encoding="utf-8").read()
ns = {}; exec(src[src.index("def record_walks"):src.index("def main():")], {"battle": battle, "autowalk": autowalk, "struct": struct, "time": time, "threading": threading}, ns)
threading.Thread(target=ns["record_walks"], args=(ee, sc, nav, lambda: alive[0], log), daemon=True).start()
time.sleep(0.5)
for k in sys.argv[1:]:
    if k.startswith("wait"): time.sleep(float(k[4:]))
    elif k.startswith("@"): ns["on_key"](k[1:], ee, sc, br, wk, say, log, gd); time.sleep(0.3)
    else: dev.key(k)
while wk.busy() or any(t.name == 'teleport' for t in threading.enumerate()): time.sleep(0.5)
time.sleep(0.5); alive[0] = False; time.sleep(0.5); nav.save()
