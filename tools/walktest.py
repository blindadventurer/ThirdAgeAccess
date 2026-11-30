"""walktest.py CATEGORY_STEPS NEXT_STEPS [ROUNDS]: the companion's scanner + autowalk + map recorder
against the dev copy: pick a scanner entry (Ctrl+PageDown CATEGORY_STEPS times, PageDown NEXT_STEPS
times), press End, fight any battle with Cross, close messages, press End again, up to ROUNDS."""
import os, sys, time, threading, struct
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(HERE), "companion"))
import menus, battle, scanner, autowalk, navmap, snap, dev
t0 = time.time()
class Say:
    def speak(self, text, interrupt):
        print("%6.1f SAY %s" % (time.time() - t0, text), flush=True)
def log(m):
    if m.startswith(("WALK", "NAV", "SCAN key", "SCAN cat")): print("%6.1f LOG %s" % (time.time() - t0, m), flush=True)
ee = snap.ee(); say = Say()
sc = scanner.Scanner(ee, say, log); nav = navmap.NavMap(log)
wk = autowalk.AutoWalk(ee, say, log, lambda: dev.render_window(dev.pid()), lambda: battle.mode(ee), nav)
src = open(os.path.join(os.path.dirname(HERE), "companion", "launch.pyw"), encoding="utf-8").read()
ns = {}; exec(src[src.index("def record_walks"):src.index("def main():")], {"battle": battle, "autowalk": autowalk, "struct": struct, "time": time}, ns)
alive = [True]
threading.Thread(target=ns["record_walks"], args=(ee, sc, nav, lambda: alive[0], log), daemon=True).start()
time.sleep(0.5)
cat, nxt = int(sys.argv[1]), int(sys.argv[2]); rounds = int(sys.argv[3]) if len(sys.argv) > 3 else 6
for _ in range(cat): sc.handle("cat_next")
for _ in range(nxt): sc.handle("next")
target = sc.selected_target()
for r in range(rounds):
    wk.start(*target)
    while wk.busy(): time.sleep(0.3)
    m = battle.mode(ee)
    x, y, z = struct.unpack("<3f", ee.read(0x003D0AB0, 12))
    goal = target[0]()
    print("%6.1f round %d mode %s pos %.1f %.1f d=%.1f" % (time.time() - t0, r, m, x, z, ((goal[0]-x)**2+(goal[2]-z)**2)**.5), flush=True)
    if ((goal[0]-x)**2+(goal[2]-z)**2)**.5 < 2: break
    for _ in range(120):
        m = battle.mode(ee)
        if m == "explore": break
        dev.key("cross"); time.sleep(1.0)
    time.sleep(1)
alive[0] = False; time.sleep(0.5); nav.save()
print("map nodes", nav.size())
