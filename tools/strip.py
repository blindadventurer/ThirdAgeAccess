"""strip.py OUT.png X0 Y0 X1 Y1 IN.png...: crop the same box from each screenshot and stack them."""
import sys
from PIL import Image
out, box, ins = sys.argv[1], tuple(int(v) for v in sys.argv[2:6]), sys.argv[6:]
crops = [Image.open(p).convert("RGB").crop(box) for p in ins]
w, h = crops[0].size
img = Image.new("RGB", (w, h * len(crops)), "white")
for i, c in enumerate(crops):
    img.paste(c, (0, i * h))
img.save(out)
