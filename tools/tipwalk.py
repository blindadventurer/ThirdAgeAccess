"""tipwalk.py PREFIX N: snapshot + screenshot, then N times: Cross, snapshot + screenshot."""
import sys, time, os
import dev, snap
pre, n = sys.argv[1], int(sys.argv[2])
shots = os.path.join(os.path.dirname(dev.HERE), "research", "shots")
for i in range(n + 1):
    if i:
        dev.key("cross"); time.sleep(1.5)
    snap.snap("%s_%d" % (pre, i)); dev.shot(os.path.join(shots, "%s_%d.png" % (pre, i)))
