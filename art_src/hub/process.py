"""Riduce gli originali alle impronte della mappa, senza sfumare i pixel."""

from pathlib import Path

from PIL import Image


ROOT = Path(__file__).resolve().parents[2]
PROPS = {
    "bench": ((64, 32), (0, 0, 64, 32)),
    "cushion": ((32, 32), (2, 10, 28, 18)),
    "empty_bowl": ((32, 32), (3, 12, 26, 16)),
    "mirror": ((32, 32), (2, 0, 28, 32)),
    "terminal": ((32, 32), (1, 0, 30, 32)),
    "window": ((32, 32), (0, 0, 32, 32)),
    "plant": ((32, 32), (2, 0, 28, 32)),
    "tally": ((32, 32), (4, 7, 24, 18)),
    "shelf": ((96, 32), (0, 0, 96, 32)),
    "lamp": ((32, 32), (5, 1, 22, 30)),
    "rug": ((160, 96), (0, 0, 160, 96)),
    "tower": ((32, 48), (0, 0, 32, 48)),
    "gpus": ((64, 32), (0, 0, 64, 32)),
    "clutter": ((64, 24), (0, 0, 64, 24)),
}


def main():
    for name, (size, (x, y, w, h)) in PROPS.items():
        original = "rug_v2" if name == "rug" else name
        source = Image.open(ROOT / f"art_src/hub/originals/{original}.png").convert("RGBA")
        alpha = source.getchannel("A").point(lambda a: 255 if a >= 128 else 0)
        source.putalpha(alpha)
        source = source.crop(alpha.getbbox()).resize((w, h), Image.Resampling.NEAREST)
        colors = source.convert("RGB").quantize(colors=24, dither=Image.Dither.NONE).convert("RGBA")
        colors.putalpha(source.getchannel("A"))
        result = Image.new("RGBA", size)
        result.paste(colors, (x, y))
        result.save(ROOT / f"assets/images/hub_{name}.png", optimize=True)


if __name__ == "__main__":
    main()
