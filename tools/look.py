"""look.py NAME: screenshot the dev window, save the hint line and battle menu crop as research/shots/NAME.png"""
import os, sys
from PIL import Image
import dev
d = os.path.join(os.path.dirname(dev.HERE), "research", "shots")
full = os.path.join(d, sys.argv[1] + "_full.png")
dev.shot(full)
src = Image.open(full).convert("RGB")
box = sys.argv[2] if len(sys.argv) > 2 else "battle"
if box == "battle":
    im = Image.new("RGB", (510, 140), "white")
    im.paste(src.crop((110, 40, 620, 90)), (0, 0)); im.paste(src.crop((110, 470, 450, 560)), (0, 50))
else:
    im = src.resize((src.width // 2, src.height // 2))
im.save(os.path.join(d, sys.argv[1] + ".png"))
