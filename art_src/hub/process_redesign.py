"""Prepara solo i due nuovi prop: gli originali precedenti restano invariati."""

from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
PROPS = {"final_door": (48, 80), "desk": (64, 40)}


def main():
    for name, size in PROPS.items():
        source = Image.open(ROOT / f"art_src/hub/originals/{name}.png").convert("RGBA")
        alpha = source.getchannel("A").point(lambda a: 255 if a >= 128 else 0)
        source.putalpha(alpha)
        source = source.crop(alpha.getbbox()).resize(size, Image.Resampling.NEAREST)
        result = source.convert("RGB").quantize(colors=24, dither=Image.Dither.NONE).convert("RGBA")
        result.putalpha(source.getchannel("A"))
        result.save(ROOT / f"assets/images/hub_{name}.png", optimize=True)


if __name__ == "__main__":
    main()
