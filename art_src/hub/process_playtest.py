"""Prop ridisegnati dopo il playtest: porte incassate, tacche e GPU.

Le due porte riusano il legno dell'originale generato; il resto è disegnato a mano.
"""

from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "assets/images"

# Toni della stanza (vedi hub_scenery.cpp), per far combaciare le battute con la parete.
WALL = (48, 40, 56)
SHADOW = (32, 24, 32)
REVEAL_LIT = (40, 30, 42)
REVEAL_DARK = (22, 16, 24)
SOFFIT = (16, 12, 18)
CASING = (120, 56, 34)
CASING_LIGHT = (176, 92, 46)
CASING_DARK = (78, 34, 26)
STONE = (112, 100, 108)
STONE_DARK = (72, 62, 72)


def finish(image, colors=32):
    """Alpha binario e palette ridotta, come richiede tools/images.py."""
    alpha = image.getchannel("A").point(lambda a: 255 if a >= 128 else 0)
    result = image.convert("RGB").quantize(colors=colors, dither=Image.Dither.NONE).convert("RGBA")
    result.putalpha(alpha)
    return result


def leaf_from_original(box, size):
    source = Image.open(ROOT / "art_src/hub/originals/final_door.png").convert("RGBA")
    return source.crop(box).convert("RGB").resize(size, Image.Resampling.BOX)


def recess(draw, w, top, bottom, jamb):
    """Cornice a filo del muro e mazzette in ombra: l'anta sta dentro lo spessore."""
    draw.rectangle((0, top, w - 1, bottom), fill=CASING)
    draw.line((0, top, w - 1, top), fill=CASING_LIGHT)
    draw.line((0, top, 0, bottom), fill=CASING_LIGHT)
    draw.line((w - 1, top + 1, w - 1, bottom), fill=CASING_DARK)
    inner = top + 3
    draw.rectangle((3, inner, w - 4, bottom), fill=SOFFIT)
    draw.rectangle((3, inner + jamb, 3 + jamb - 1, bottom), fill=REVEAL_LIT)
    draw.rectangle((w - 4 - jamb + 1, inner + jamb, w - 4, bottom), fill=REVEAL_DARK)
    return 3 + jamb, inner + jamb, w - 4 - jamb


def threshold(draw, w, y):
    draw.rectangle((2, y, w - 3, y + 1), fill=STONE)
    draw.line((2, y + 1, w - 3, y + 1), fill=STONE_DARK)


def final_door():
    w, h = 48, 64
    image = Image.new("RGBA", (w, h))
    draw = ImageDraw.Draw(image)
    left, inner, right = recess(draw, w, 5, 61, 3)
    fan = leaf_from_original((288, 90, 680, 330), (right - left + 1, 8))
    image.paste(fan, (left, inner))
    draw.rectangle((left, inner + 8, right, inner + 8), fill=CASING_DARK)
    leaf = leaf_from_original((190, 390, 778, 1550), (right - left + 1, 61 - inner - 9))
    image.paste(leaf, (left, inner + 9))
    draw.line((left, inner + 9, left, 61), fill=SOFFIT)
    threshold(draw, w, 62)
    image.save(OUT / "hub_final_door.png", optimize=True)


DIGITS = {
    "2": ["111", "001", "111", "100", "111"],
    "1": ["010", "110", "010", "010", "111"],
    "0": ["111", "101", "101", "101", "111"],
    ".": ["0", "0", "0", "0", "1"],
}


def aula_door():
    w, h = 32, 64
    image = Image.new("RGBA", (w, h))
    draw = ImageDraw.Draw(image)
    left, inner, right = recess(draw, w, 13, 61, 2)
    paint, paint_dark, paint_light = (92, 104, 112), (62, 70, 80), (128, 140, 146)
    draw.rectangle((left, inner, right, 61), fill=paint)
    draw.line((left, inner, right, inner), fill=paint_light)
    draw.line((left, inner, left, 61), fill=REVEAL_DARK)
    draw.line((right, inner, right, 61), fill=paint_dark)
    # Oblò verticale delle porte d'aula, con la rete del vetro armato.
    draw.rectangle((left + 4, inner + 4, left + 9, inner + 17), fill=(28, 34, 46))
    draw.rectangle((left + 4, inner + 4, left + 9, inner + 17), outline=paint_dark)
    for y in range(inner + 7, inner + 16, 3):
        draw.line((left + 5, y, left + 8, y), fill=(44, 52, 66))
    draw.rectangle((right - 4, inner + 22, right - 1, inner + 23), fill=(176, 178, 186))
    draw.point((right - 4, inner + 24), fill=(120, 122, 130))
    draw.rectangle((left + 1, 56, right - 1, 60), fill=(118, 120, 128))
    draw.line((left + 1, 56, right - 1, 56), fill=(160, 162, 170))
    threshold(draw, w, 62)
    text = "21.0.1"
    width = sum(len(DIGITS[c][0]) + 1 for c in text) - 1
    px = (w - width - 4) // 2
    draw.rectangle((px, 2, px + width + 3, 10), fill=(214, 212, 204))
    draw.rectangle((px, 2, px + width + 3, 10), outline=(120, 118, 116))
    x = px + 2
    for c in text:
        for row, bits in enumerate(DIGITS[c]):
            for col, bit in enumerate(bits):
                if bit == "1":
                    draw.point((x + col, 4 + row), fill=(34, 40, 64))
        x += len(DIGITS[c][0]) + 1
    image.save(OUT / "hub_aula_door.png", optimize=True)


GPU_STYLES = {
    "red": {"body": (196, 40, 44), "light": (236, 96, 86), "dark": (124, 22, 30), "accent": (236, 96, 86)},
    "red_black": {"body": (34, 32, 38), "light": (70, 66, 74), "dark": (18, 16, 20), "accent": (210, 40, 44)},
    "black_orange": {"body": (30, 28, 32), "light": (64, 58, 60), "dark": (14, 12, 16), "accent": (186, 88, 24)},
    "black_grey": {"body": (32, 32, 38), "light": (72, 72, 80), "dark": (16, 16, 20), "accent": (138, 140, 148)},
}


def gpu(draw, x, y, style, w=28):
    s = GPU_STYLES[style]
    draw.rectangle((x + 1, y + 11, x + w + 1, y + 12), fill=SHADOW)
    draw.rectangle((x, y, x + w - 1, y + 7), fill=s["body"])
    draw.line((x, y, x + w - 1, y), fill=s["light"])
    draw.rectangle((x, y + 8, x + w - 1, y + 10), fill=s["dark"])
    for gx in range(x + 7, x + w - 3, 3):
        draw.point((gx, y + 9), fill=(204, 160, 64))
    # Staffa metallica delle uscite video sul lato corto.
    draw.rectangle((x - 2, y - 1, x - 1, y + 10), fill=(170, 172, 180))
    draw.line((x - 1, y - 1, x - 1, y + 10), fill=(110, 112, 120))
    if style in ("red_black", "black_orange"):
        draw.line((x + 1, y + 7, x + w - 2, y + 7), fill=s["accent"])
        draw.line((x + w - 2, y + 1, x + w - 2, y + 6), fill=s["accent"])
    if style == "black_grey":
        draw.rectangle((x + 1, y + 1, x + 4, y + 6), fill=s["accent"])
        draw.rectangle((x + w - 4, y + 1, x + w - 2, y + 6), fill=s["accent"])
    for cx in (x + 9, x + 19):
        draw.ellipse((cx - 4, y, cx + 4, y + 7), fill=(20, 18, 22))
        draw.ellipse((cx - 4, y, cx + 4, y + 7), outline=s["accent"] if style != "red" else s["dark"])
        draw.line((cx - 2, y + 2, cx + 2, y + 5), fill=(64, 62, 70))
        draw.line((cx + 2, y + 2, cx - 2, y + 5), fill=(64, 62, 70))
        draw.rectangle((cx - 1, y + 3, cx, y + 4), fill=s["accent"] if style != "red" else s["light"])


def gpus():
    image = Image.new("RGBA", (64, 32))
    draw = ImageDraw.Draw(image)
    gpu(draw, 3, 2, "red")
    gpu(draw, 35, 4, "black_grey")
    gpu(draw, 4, 18, "red_black")
    gpu(draw, 34, 19, "black_orange")
    image.save(OUT / "hub_gpus.png", optimize=True)


def tally():
    """Tacche incise nell'intonaco della parete sinistra: chiaro inciso, ombra a destra."""
    image = Image.new("RGBA", (18, 28))
    draw = ImageDraw.Draw(image)
    scratch, groove, fresh = (184, 166, 168), (22, 16, 24), (236, 222, 206)
    for gx, gy in ((0, 0), (8, 15)):
        for i in range(4):
            x = gx + 1 + i * 2
            draw.line((x + 1, gy + 1, x + 1, gy + 12), fill=groove)
            draw.line((x, gy, x, gy + 11), fill=fresh if (gx, i) == (8, 3) else scratch)
        draw.line((gx + 1, gy + 10, gx + 9, gy + 3), fill=groove)
        draw.line((gx, gy + 10, gx + 9, gy + 2), fill=scratch)
    image.save(OUT / "hub_tally.png", optimize=True)


def main():
    tally()
    final_door()
    aula_door()
    gpus()
    for name in ("tally", "final_door", "aula_door", "gpus"):
        path = OUT / f"hub_{name}.png"
        finish(Image.open(path).convert("RGBA")).save(path, optimize=True)


if __name__ == "__main__":
    main()
