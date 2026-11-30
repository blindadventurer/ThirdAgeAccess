"""RAM snapshots of the dev PCSX2 through EEmem: snap.py NAME -> research/snaps/NAME.bin"""
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(HERE), "companion"))
sys.path.insert(0, HERE)
import dev, ram

def ee():
    return ram.EERam(dev.pid(), dev.EXE)

def snap(name):
    d = os.path.join(os.path.dirname(HERE), "research", "snaps")
    os.makedirs(d, exist_ok=True)
    data = ee().snapshot()
    open(os.path.join(d, name + ".bin"), "wb").write(data)
    return data

if __name__ == "__main__":
    for n in sys.argv[1:]:
        snap(n)
