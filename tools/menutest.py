"""menutest.py SECONDS: run the companion's MenuReader against the dev PCSX2, printing what it would speak."""
import os
import sys
import threading
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(HERE), "companion"))
import dev  # noqa: E402
import menus  # noqa: E402
import ram  # noqa: E402


class Print:
    def speak(self, text, interrupt):
        print("%.2f SPEAK%s %s" % (time.time() % 1000, "!" if interrupt else " ", text), flush=True)


def log(msg):
    print("%.2f %s" % (time.time() % 1000, msg), flush=True)


end = time.time() + float(sys.argv[1])
reader = menus.MenuReader(ram.EERam(dev.pid(), dev.EXE), Print(), log, baseline=True)
reader.run(lambda: time.time() < end)
