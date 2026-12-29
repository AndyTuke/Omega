"""Makes the README's panel pictures from the ones GitHub's check run draws.

    gh run download <run> -p "panel-*" -D build/pics
    python scripts/readme-pictures.py build/pics
"""
import pathlib, sys
from PIL import Image

out = pathlib.Path(__file__).resolve().parent.parent / "docs" / "images"
out.mkdir(exist_ok=True)
for picture in sorted(pathlib.Path(sys.argv[1]).glob("panel-*/*.png")):
    image = Image.open(picture).convert("RGB")
    bar = round(image.height * 47 / 792)  # the preset bar over the panel is not part of the instrument
    image.crop((0, bar, image.width, image.height)).resize((1200, round(1200 * (image.height - bar) / image.width)), Image.LANCZOS).save(out / f"{picture.stem}.jpg", quality=86, optimize=True)
    print(picture.stem)
