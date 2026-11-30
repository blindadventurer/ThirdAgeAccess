"""keywalk.py PREFIX KEY...: snapshot + screenshot, then for each key: press, snapshot + screenshot."""
import sys, time, os
import dev, snap
pre = sys.argv[1]
shots = os.path.join(os.path.dirname(dev.HERE), "research", "shots")
for i, k in enumerate([None] + sys.argv[2:]):
    if k:
        if k.startswith("wait"): time.sleep(float(k[4:]))
        else: dev.key(k); time.sleep(1.0)
    snap.snap("%s_%d" % (pre, i)); dev.shot(os.path.join(shots, "%s_%d.png" % (pre, i)))
