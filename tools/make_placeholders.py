"""Tileset provvisorio in assets/, finché non arriva quello vero. Non sovrascrive senza --overwrite."""

from __future__ import annotations

import argparse
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parent.parent
ASSETS = ROOT / "assets"


def tileset() -> Image.Image:
    # 0 pavimento, 1 pavimento chiaro, 2 muro, 3 bordo muro, 4 scaffale, 5 porta, 6 tappeto, 7 nero
    img = Image.new("RGBA", (128, 16), (0, 0, 0, 255))
    d = ImageDraw.Draw(img)

    def tile(i: int, fill, border=None):
        x = i * 16
        d.rectangle([x, 0, x + 15, 15], fill=fill)
        if border:
            d.rectangle([x, 0, x + 15, 15], outline=border)
        return x

    tile(0, (46, 40, 56), (40, 34, 50))
    tile(1, (70, 62, 84), (60, 52, 74))
    x = tile(2, (90, 84, 110))
    for y in (3, 8, 13):
        d.line([x, y, x + 15, y], fill=(70, 66, 90))
    tile(3, (120, 112, 140), (90, 84, 110))
    x = tile(4, (80, 52, 34))
    for y in (4, 9, 14):
        d.line([x + 1, y, x + 14, y], fill=(50, 30, 20))
    for bx, col in ((2, (180, 60, 60)), (5, (60, 120, 180)), (9, (200, 180, 70)), (12, (90, 160, 90))):
        d.rectangle([x + bx, 1, x + bx + 1, 3], fill=col)
    x = tile(5, (60, 44, 30), (200, 170, 90))
    d.point((x + 12, 8), fill=(230, 210, 120))
    tile(6, (120, 40, 70), (150, 60, 90))
    tile(7, (0, 0, 0))
    return img


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--overwrite", action="store_true")
    args = parser.parse_args()

    files = {"tilesets/placeholder.png": tileset().resize((256, 32), Image.NEAREST)}

    for rel, img in files.items():
        path = ASSETS / rel
        if path.exists() and not args.overwrite:
            print(f"esiste già, saltato: {rel}")
            continue
        path.parent.mkdir(parents=True, exist_ok=True)
        img.save(path)
        print(f"scritto: {rel}")


if __name__ == "__main__":
    main()
