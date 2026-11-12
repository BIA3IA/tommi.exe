"""Rasterizza il logo ufficiale per gli adesivi nelle stanze."""

from io import BytesIO
from pathlib import Path
import subprocess

from PIL import Image


ROOT = Path(__file__).resolve().parents[2]
SOURCE = Path(__file__).with_name("Logo.svg")


def main():
    rendered = subprocess.run(
        ["rsvg-convert", "--width", "16", "--height", "16", str(SOURCE)],
        check=True,
        stdout=subprocess.PIPE,
    ).stdout
    source = Image.open(BytesIO(rendered)).convert("RGBA")
    alpha = source.getchannel("A").point(lambda a: 255 if a >= 128 else 0)
    result = source.convert("RGB").quantize(colors=4, dither=Image.Dither.NONE).convert("RGBA")
    result.putalpha(alpha)
    result.save(ROOT / "assets/images/polinetwork_logo_16.png", optimize=True)


if __name__ == "__main__":
    main()
