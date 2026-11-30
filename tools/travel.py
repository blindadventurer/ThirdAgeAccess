"""travel.py X Z [STOP]: goto.py with battles handled: in battle Cross is pressed until the
after-battle screens are passed, then the walk resumes. Tips and notices are closed with Cross."""
import math, sys, time
import goto, snap, dev
sys.path.insert(0, "../companion")
import battle

def settle(ee):
    for _ in range(200):
        m = battle.mode(ee)
        k = ee.read32(0x003B2B88)
        if m == "explore" and k == 0:
            return
        dev.key("cross"); time.sleep(0.8 if m == "battle" else 1.2)

def main():
    tx, tz = float(sys.argv[1]), float(sys.argv[2]); stop = float(sys.argv[3]) if len(sys.argv) > 3 else 2.0
    ee = snap.ee()
    for leg in range(40):
        settle(ee)
        x, y, z = goto.pos(ee)
        if math.hypot(tx - x, tz - z) < stop:
            print("arrived", x, y, z); return
        sys.argv = ["goto", str(tx), str(tz), str(stop)]
        goto.main()
    print("gave up", goto.pos(ee))

main()
