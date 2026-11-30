"""scantest.py KEY...: run the companion's Scanner against the dev copy, speech printed."""
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(HERE), "companion"))
import scanner, snap

class Say:
    def speak(self, text, interrupt):
        print("SAY%s %s" % ("!" if interrupt else " ", text))

sc = scanner.Scanner(snap.ee(), Say(), lambda m: print("LOG", m))
for k in sys.argv[1:]:
    sc.handle(k)
