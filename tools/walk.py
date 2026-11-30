"""walk.py PREFIX IDX0 KEY:IDX KEY:IDX ...: snapshot, then press each key and snapshot again.

Snapshots go to research/snaps/PREFIX_N.bin; prints the ndiff arguments (name=idx)."""
import os, sys, time
import dev, snap
prefix = sys.argv[1]
args = []
snap.snap("%s_0" % prefix); args.append("%s_0=%s" % (prefix, sys.argv[2]))
for n, step in enumerate(sys.argv[3:], 1):
    k, idx = step.split(":")
    dev.key(k)
    time.sleep(0.8)
    snap.snap("%s_%d" % (prefix, n))
    if os.environ.get("SHOT"):
        dev.shot(os.path.join(os.path.dirname(dev.HERE), "research", "shots", "%s_%d.png" % (prefix, n)))
    args.append("%s_%d=%s" % (prefix, n, idx))
print(" ".join(args))
