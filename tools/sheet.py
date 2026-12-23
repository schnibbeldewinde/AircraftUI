# Contact sheet of rendered examples. usage: sheet.py out.png cols name...
import sys
from PIL import Image, ImageDraw

out, cols, names = sys.argv[1], int(sys.argv[2]), sys.argv[3:]
im = [Image.open(f"build/img/{n}.ppm") for n in names]
im = [i.resize((i.width * 4, i.height * 4), 0) if i.height <= 64 else i for i in im]
W, H = max(i.width for i in im) + 8, max(i.height for i in im) + 20
o = Image.new("RGB", (W * cols, H * ((len(im) + cols - 1) // cols)), (60, 60, 70))
d = ImageDraw.Draw(o)
for k, (n, i) in enumerate(zip(names, im)):
    x, y = k % cols * W + 4, k // cols * H + 16
    o.paste(i, (x, y))
    d.text((x, y - 14), n, fill="white")
o.save(out)
