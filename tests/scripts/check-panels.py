"""Finds lettering on a panel that touches, crosses or runs under something else.

  omega-<device>-preview X.png scale 2.4 text      (writes X.png, X.mask.png and X.txt)
  python tests/scripts/check-panels.py X.png [Y.png ...] [--sheet folder]

For each piece of lettering it looks at a thin ring just outside the ink in the finished picture. On a clean panel the
ring is all one colour; where it is not, the lettering is touching a line, a knob, a switch or other lettering. It also
reports lettering cut off at its edge. A hit is a place to look at, not a verdict: --sheet saves a crop of each one.
"""
import sys; sys.stdout.reconfigure (encoding="utf-8")  # note names have sharps
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw
from scipy.ndimage import binary_dilation

NEAR = 3        # picture pixels between lettering and its neighbour that count as touching
STRONG = 70     # how different a ring pixel is from the ring's usual colour (0 to 255) to count
FEW = 5         # ring pixels that may differ before it counts


def runs(path):
    for line in path.with_suffix(".txt").read_text(encoding="utf-8").splitlines():
        x, y, w, h, colour, cut, text = line.split("\t", 6)
        if text.strip():
            yield float(x), float(y), float(w), float(h), colour, float(cut), text


def check(path):
    picture = np.asarray(Image.open(path).convert("RGB")).astype(np.int16)
    lettering = np.asarray(Image.open(path.with_suffix(".mask.png")).convert("L"))
    ink = lettering > 40
    high, wide = ink.shape
    disc = np.hypot(*np.mgrid[-NEAR:NEAR + 1, -NEAR:NEAR + 1]) <= NEAR + 0.3
    hits, seen = [], []
    # Engraved lettering is drawn twice, a pixel or two apart: the last one, on top, is the one to look at.
    for x, y, w, h, colour, cut, text in reversed(list(runs(path))):
        if any(t == text and abs(a - x) < 5 and abs(b - y) < 5 for a, b, t in seen):
            continue
        seen.append((x, y, text))
        pad = NEAR + 3
        l, t = max(0, int(x) - pad), max(0, int(y) - pad)
        r, b = min(wide, int(x + w) + pad + 1), min(high, int(y + h) + pad + 1)
        if r - l < 3 or b - t < 3:
            continue
        near = ink[t:b, l:r]
        own = np.zeros_like(near)
        own[max(0, int(y) - 1 - t):int(y + h) + 2 - t, max(0, int(x) - 1 - l):int(x + w) + 2 - l] = True
        own &= near
        if not own.any():
            continue
        ring = binary_dilation(own, disc) & ~binary_dilation(own, iterations=1)
        area = picture[t:b, l:r]
        # The usual colour is taken locally along the lettering, so a shaded panel is not a hit.
        usual = np.median(area[ring], axis=0)
        # How much of the lettering shows in its own colour; none at all means it is behind another part of the window.
        core = own & (lettering[t:b, l:r] > 250)
        shown = 1.0
        if colour.startswith("ff") and core.sum() > 10:
            drawn = np.array([int(colour[i:i + 2], 16) for i in (2, 4, 6)])
            shown = (np.abs(area[core] - drawn).max(axis=1) < 45).mean()
            if shown < 0.12:
                continue
        differs = np.abs(area - usual).max(axis=2) > STRONG
        bad = ring & differs
        other = bad & near
        why = []
        if cut > 0.7:
            why.append(f"cut off {cut:.1f}")
        if shown < 0.3:
            why.append(f"covered, {100 * shown:.0f} % shows")
        if other.sum() >= FEW:
            why.append(f"lettering {other.sum()}")
        if (bad & ~near).sum() >= FEW:
            why.append(f"touches {(bad & ~near).sum()}")
        if why:
            hits.append((x, y, w, h, text, ", ".join(why)))
    return sorted(hits, key=lambda hit: (hit[1], hit[0]))


def sheet(path, hits, folder):
    """Every hit of one panel as numbered crops on one picture."""
    picture = Image.open(path).convert("RGB")
    cell_w, cell_h, across = 300, 150, 6
    out = Image.new("RGB", (cell_w * across, cell_h * ((len(hits) + across - 1) // across)), "magenta")
    for n, (x, y, w, h, *_ ) in enumerate(hits):
        cx, cy = int(x + w / 2), int(y + h / 2)
        half_w, half_h = max(cell_w // 2 - 2, int(w / 2) + 12), cell_h // 2 - 2
        crop = picture.crop((cx - half_w, cy - half_h, cx + half_w, cy + half_h))
        crop.thumbnail((cell_w - 4, cell_h - 4))
        at = (n % across * cell_w + 2, n // across * cell_h + 2)
        out.paste(crop, at)
        ImageDraw.Draw(out).text((at[0] + 2, at[1] + 1), str(n + 1), fill="magenta")
    out.save(folder / (path.stem + ".hits.png"))


def main():
    args = sys.argv[1:]
    folder = None
    if "--sheet" in args:
        i = args.index("--sheet")
        folder = Path(args[i + 1])
        del args[i:i + 2]
    for name in args:
        path = Path(name)
        hits = check(path)
        print(f"{path.stem}: {len(hits)} places to look at")
        for n, (x, y, w, h, text, why) in enumerate(hits, 1):
            print(f"  {n:3} {x:6.0f},{y:5.0f}  {text[:40]!r}: {why}")
        if folder and hits:
            sheet(path, hits, folder)


main()
