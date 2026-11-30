"""tele.py X Y Z ADDR [ADDR...]: write the hero position x, y, z at each address (hex) in the dev copy,
then print every known copy for 2 s (teleport research)."""
import sys, struct, time
sys.path.insert(0, __import__("os").path.dirname(__file__)); import snap
COPIES = [0x003a4020, 0x003a6ee0, 0x003d0ab0, 0x00402e50, 0x004aa6c0, 0x004aa8c0, 0x004c0d00, 0x00c33e30, 0x00cd0620, 0x00cd0630]
e = snap.ee()
x, y, z = map(float, sys.argv[1:4])
for a in sys.argv[4:]:
    e.write(int(a, 16), struct.pack("<3f", x, y, z))
for t in range(5):
    print(" ".join("%08x:%.1f,%.1f,%.1f" % ((a,) + struct.unpack("<3f", e.read(a, 12))) for a in COPIES))
    time.sleep(0.5)
