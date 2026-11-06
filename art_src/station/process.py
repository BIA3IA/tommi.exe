"""Porta gli originali alle impronte della mappa con il pipeline del HUB."""

from pathlib import Path

from PIL import Image


ROOT = Path(__file__).resolve().parents[2]
PROPS = {
    "board": ((96, 32), (0, 0, 96, 32)),
    "clock": ((32, 32), (0, 0, 32, 32)),
    "bench": ((32, 64), (1, 1, 30, 62)),
    "terminal": ((32, 32), (1, 0, 30, 32)),
    "ticket": ((32, 32), (1, 0, 30, 32)),
    "vending": ((32, 32), (1, 0, 30, 32)),
    "lost_property": ((32, 32), (1, 0, 30, 32)),
    "puddle": ((32, 32), (1, 6, 30, 22)),
    "table": ((32, 32), (1, 2, 30, 30)),
    "shop": ((96, 64), (0, 0, 96, 64)),
    "stairs": ((32, 64), (0, 0, 32, 64)),
    "lamp": ((16, 24), (1, 0, 14, 24)),
    "poster": ((24, 32), (0, 0, 24, 32)),
    "timetable": ((24, 32), (0, 0, 24, 32)),
}


def main():
    for name, (size, (x, y, w, h)) in PROPS.items():
        source = Image.open(ROOT / f"art_src/station/originals/{name}.png").convert("RGBA")
        alpha = source.getchannel("A").point(lambda a: 255 if a >= 128 else 0)
        source.putalpha(alpha)
        source = source.crop(alpha.getbbox()).resize((w, h), Image.Resampling.NEAREST)
        colors = source.convert("RGB").quantize(colors=24, dither=Image.Dither.NONE).convert("RGBA")
        colors.putalpha(source.getchannel("A"))
        result = Image.new("RGBA", size)
        result.paste(colors, (x, y))
        result.save(ROOT / f"assets/images/station_{name}.png", optimize=True)


if __name__ == "__main__":
    main()
