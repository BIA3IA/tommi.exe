"""Adatta i prop alle impronte della stanza con la pipeline del HUB."""

from pathlib import Path

from PIL import Image


ROOT = Path(__file__).resolve().parents[2]
PROPS = {
    "monitor": ((32, 38), (0, 0, 32, 38)),
    "rack": ((32, 80), (0, 0, 32, 80)),
    "desk": ((128, 32), (0, 0, 128, 32)),
    "chair": ((48, 48), (0, 0, 48, 48)),
    "apples": ((32, 32), (1, 4, 30, 26)),
}


def main():
    for name, (size, (x, y, w, h)) in PROPS.items():
        source = Image.open(ROOT / f"art_src/observer/originals/{name}.png").convert("RGBA")
        alpha = source.getchannel("A").point(lambda a: 255 if a >= 128 else 0)
        source.putalpha(alpha)
        source = source.crop(alpha.getbbox()).resize((w, h), Image.Resampling.NEAREST)
        colors = source.convert("RGB").quantize(colors=24, dither=Image.Dither.NONE).convert("RGBA")
        colors.putalpha(source.getchannel("A"))
        result = Image.new("RGBA", size)
        result.paste(colors, (x, y))
        result.save(ROOT / f"assets/images/observer_{name}.png", optimize=True)


if __name__ == "__main__":
    main()
