"""Ritratto 64×64 per i dialoghi, ritagliato dalla vista frontale di PixelLab senza ridurla.

Uso: uv run --project tools python tools/make_portrait.py art_src/pixellab/bia.zip bia [--dx N] [--dy N] [--scale 2]

Il riquadro parte dalla cima della testa ed è centrato sui pixel della testa; --dx/--dy lo spostano
a mano quando il centraggio automatico non convince (capelli voluminosi, orecchie del gatto…).
Scrive assets/portraits/<nome>_neutral.png.
"""

from __future__ import annotations

import argparse
from pathlib import Path

from PIL import Image

from import_pixellab import downscale, load_frames

ROOT = Path(__file__).resolve().parent.parent
SIZE = 64
HEAD_ROWS = 40  # quante righe dalla cima considerare "testa" per trovarne il centro


def crop_portrait(front: Image.Image, dx: int = 0, dy: int = 0, scale: int = 1) -> Image.Image:
    alpha = front.getchannel("A")
    x0, top, x1, _ = alpha.getbbox()
    head = alpha.crop((x0, top, x1, top + HEAD_ROWS))
    xs = [x for y in range(head.height) for x in range(head.width) if head.getpixel((x, y)) == 255]
    center = x0 + (sum(xs) // len(xs) if xs else head.width // 2)
    size = SIZE * scale
    left = center - size // 2 + dx
    window = front.crop((left, top + dy, left + size, top + dy + size))
    return downscale(window, scale) if scale > 1 else window


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("zip", type=Path)
    parser.add_argument("name")
    parser.add_argument("--dx", type=int, default=0)
    parser.add_argument("--dy", type=int, default=0)
    parser.add_argument("--scale", type=int, default=1, help="2: ritaglia 128×128 e lo riduce, per teste molto grandi")
    args = parser.parse_args()

    front = load_frames(args.zip)["down"]["still"][0]
    out = ROOT / "assets" / "portraits" / f"{args.name}_neutral.png"
    crop_portrait(front, args.dx, args.dy, args.scale).save(out)
    print(f"scritto {out.relative_to(ROOT)}")


if __name__ == "__main__":
    main()
