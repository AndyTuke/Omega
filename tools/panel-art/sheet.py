# Lays the rendered parts out on a dark panel colour, enlarged, to look them over in one picture.
import sys, glob, os
from PIL import Image
src, out = sys.argv[1], sys.argv[2]
names = sys.argv[3].split(',') if len(sys.argv) > 3 else None
sheet = Image.new('RGB', (1500, 1000), (38, 38, 41)); x = y = row = 0
for p in sorted(glob.glob(os.path.join(src, '*.webp'))):
    n = os.path.splitext(os.path.basename(p))[0]
    if names and n not in names: continue
    im = Image.open(p).convert('RGBA')
    if im.height > 1000: im = im.crop((0, 0, im.width, 900))
    if x + im.width > sheet.width: x, y, row = 0, y + row + 8, 0
    sheet.paste(im, (x, y), im); x += im.width + 8; row = max(row, im.height)
sheet.save(out)
