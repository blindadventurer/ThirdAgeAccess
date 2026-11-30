"""explore.py MINUTES: bake the map of walked places on the dev copy. Repeatedly walks (with the
companion's autowalk, routes and recorder) to the nearest point of interest not tried yet:
scanner entries of every category and every trigger handle of the level. Battles are fought
with Cross, cutscenes skipped with Start, messages closed with Cross."""
import os, sys, time, threading, struct, math
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(HERE), "companion"))
import battle, scanner, autowalk, navmap, snap, dev
t0 = time.time(); budget = float(sys.argv[1]) * 60
def out(m): print("%7.1f %s" % (time.time() - t0, m), flush=True)
class Say:
    def speak(self, text, interrupt): pass
def log(m):
    if m.startswith(("WALK end", "WALK start", "NAV level")): out(m)
ee = snap.ee()
sc = scanner.Scanner(ee, Say(), log); nav = navmap.NavMap(log)
wk = autowalk.AutoWalk(ee, Say(), log, lambda: dev.render_window(dev.pid()), lambda: battle.mode(ee), nav)
src = open(os.path.join(os.path.dirname(HERE), "companion", "launch.pyw"), encoding="utf-8").read()
ns = {}; exec(src[src.index("def record_walks"):src.index("def main():")], {"battle": battle, "autowalk": autowalk, "struct": struct, "time": time}, ns)
alive = [True]
threading.Thread(target=ns["record_walks"], args=(ee, sc, nav, lambda: alive[0], log), daemon=True).start()

def settle():
    for k in range(240):
        m = battle.mode(ee)
        if m == "explore":
            return
        dev.key("start" if (m == "other" and k % 4 == 3) else "cross"); time.sleep(1.0)

def targets():
    """(key, position) of every point of interest: pool entries and trigger handles."""
    sc._load_names()
    out_ = {}
    head, slots = sc._walk()
    for slot, nid, etype, pos, raw in slots:
        if etype in (0x22, 0x00) and pos[1] > -150:
            out_[("e", nid)] = pos
    data = ee.snapshot(); at = data.find(scanner.HANDLE_SIG)
    while at >= 0:
        q = at - 0x24
        if q % 4 == 0:
            nid, blob = struct.unpack_from("<I", data, q + 4)[0], struct.unpack_from("<I", data, q + 0x1C)[0]
            if 0x00100000 <= blob < 0x02000000 - 0x80:
                pos = struct.unpack_from("<3f", data, blob + 0x70)
                if all(math.isfinite(v) for v in pos) and pos[1] > -150 and abs(pos[0]) + abs(pos[2]) > 1:
                    out_[("h", nid)] = pos
        at = data.find(scanner.HANDLE_SIG, at + 4)
    return out_

tried = {}
time.sleep(1)
while time.time() - t0 < budget:
    settle()
    hero = struct.unpack("<3f", ee.read(0x003D0AB0, 12))
    ts = targets()
    cand = [(math.dist(hero, p), k, p) for k, p in ts.items() if tried.get(k, 0) < 2 and math.dist(hero, p) > 3 and abs(p[1] - hero[1]) < 15]
    if not cand:
        out("nothing left to try"); break
    cand.sort(key=lambda c: (tried.get(c[1], 0), c[0]))
    d, k, p = cand[0]
    tried[k] = tried.get(k, 0) + 1
    out("target %s %s at %.0f m (%d nodes)" % (k, sc.names.get(k[1], "?"), d, nav.size()))
    wk.start(lambda p=p: p, "%s" % (k,))
    while wk.busy(): time.sleep(0.3)
    if math.dist(struct.unpack("<3f", ee.read(0x003D0AB0, 12)), p) < 3:
        tried[k] = 9
alive[0] = False; time.sleep(0.5); nav.save()
out("done, %d nodes" % nav.size())
