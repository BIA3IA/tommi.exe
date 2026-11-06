"""Ritaglia l'atlante originale e prepara prop indicizzati con alpha binario."""

from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
# Ritagli espliciti: nessun alone dell'atlante entra nelle celle vicine.
PROPS = {
    "desk": ((16, 160, 370, 440), (128, 32)),
    "projector": ((392, 138, 758, 435), (96, 48)),
    "lectern": ((774, 196, 1146, 442), (64, 32)),
    "clock": ((1216, 154, 1468, 416), (32, 32)),
    "window": ((60, 548, 326, 944), (32, 64)),
    "board": ((384, 610, 768, 900), (96, 40)),
    "poster": ((828, 578, 1088, 918), (32, 48)),
    "exit": ((1200, 570, 1486, 938), (32, 32)),
}


def main():
    atlas = Image.open(ROOT / "art_src/aula/originals/props.png").convert("RGBA")
    for name, (crop, size) in PROPS.items():
        source = atlas.crop(crop)
        alpha = source.getchannel("A").point(lambda a: 255 if a >= 128 else 0)
        source.putalpha(alpha)
        source = source.crop(alpha.getbbox()).resize(size, Image.Resampling.NEAREST)
        result = source.convert("RGB").quantize(colors=24, dither=Image.Dither.NONE).convert("RGBA")
        result.putalpha(source.getchannel("A"))
        result.save(ROOT / f"assets/images/aula_{name}.png", optimize=True)
    door = Image.open(ROOT / "assets/images/aula_exit.png")
    door.save(ROOT / "assets/images/hub_aula_door.png", optimize=True)


if __name__ == "__main__":
    main()
