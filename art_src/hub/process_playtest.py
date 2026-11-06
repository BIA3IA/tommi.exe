"""Prop ridisegnati dopo il playtest: porte incassate, finestra laterale, G5 e GPU.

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


def side_window():
    """Finestra vista sulla parete laterale: stretta, dentro la faccia del muro."""
    w, h = 18, 32
    image = Image.new("RGBA", (w, h))
    draw = ImageDraw.Draw(image)
    frame, frame_light, frame_dark = (188, 95, 52), (238, 144, 60), (120, 54, 40)
    draw.rectangle((0, 0, w - 1, h - 4), fill=SOFFIT)
    draw.rectangle((1, 1, w - 2, h - 5), fill=frame)
    draw.rectangle((3, 3, w - 4, h - 7), fill=(14, 27, 63))
    for x, y, c in [(5, 8, (57, 107, 133)), (9, 5, (220, 220, 200)), (12, 11, (57, 107, 133)),
                    (6, 15, (252, 212, 139)), (11, 19, (252, 212, 139)), (5, 21, (225, 123, 49))]:
        draw.point((x, y), fill=c)
    draw.rectangle((10, 6, 12, 8), fill=(240, 232, 200))
    draw.point((12, 6), fill=(14, 27, 63))
    draw.rectangle((3, 22, w - 4, h - 7), fill=(30, 26, 52))
    for x in (4, 7, 10, 13):
        draw.rectangle((x, 20 + x % 3, x + 1, h - 7), fill=(40, 34, 62))
    draw.line((w // 2, 3, w // 2, h - 7), fill=frame)
    draw.line((3, 13, w - 4, 13), fill=frame)
    draw.line((1, 1, w - 2, 1), fill=frame_light)
    draw.line((1, 1, 1, h - 5), fill=frame_light)
    draw.line((w - 2, 2, w - 2, h - 5), fill=frame_dark)
    draw.rectangle((0, h - 4, w - 1, h - 2), fill=frame_light)
    draw.line((0, h - 1, w - 1, h - 1), fill=frame_dark)
    image.save(OUT / "hub_window.png", optimize=True)


def g5_tower():
    """Power Mac G5: alluminio, maniglie ad anello e griglia frontale fitta e leggera."""
    w, h = 32, 48
    image = Image.new("RGBA", (w, h))
    draw = ImageDraw.Draw(image)
    edge, side, side_light, side_dark = (78, 80, 90), (196, 198, 204), (226, 228, 232), (150, 152, 160)
    front, dot, top = (176, 178, 186), (138, 140, 150), (214, 216, 222)
    floor_shadow = SHADOW
    draw.rectangle((2, 44, 30, 47), fill=floor_shadow)
    # Maniglie: due anelli sopra e due piedi sotto, sui bordi di fronte e retro.
    for x0, x1 in ((2, 8), (18, 29)):
        draw.rectangle((x0, 0, x1, 5), fill=side_light, outline=edge)
        draw.rectangle((x0 + 2, 2, x1 - 2, 3), fill=(60, 58, 68))
        draw.rectangle((x0, 41, x1, 45), fill=side, outline=edge)
        draw.rectangle((x0 + 2, 43, x1 - 2, 44), fill=floor_shadow)
    draw.rectangle((2, 5, 29, 9), fill=top, outline=edge)
    draw.rectangle((2, 9, 18, 42), fill=side, outline=edge)
    draw.line((3, 10, 3, 41), fill=side_light)
    draw.line((4, 10, 17, 10), fill=side_light)
    draw.rectangle((4, 34, 17, 41), fill=(186, 188, 196))
    draw.line((17, 11, 17, 41), fill=side_dark)
    draw.rectangle((18, 9, 29, 42), fill=front, outline=edge)
    draw.line((19, 12, 28, 12), fill=(96, 98, 108))
    for y in range(15, 40):
        for x in range(20, 28):
            if (x + y) % 2 == 0 and y % 2 == 1:
                draw.point((x, y), fill=dot)
    draw.point((27, 13), fill=(220, 222, 228))
    draw.line((30, 10, 30, 42), fill=side_dark)
    image.save(OUT / "hub_tower.png", optimize=True)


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
    side_window()
    g5_tower()
    gpus()
    for name in ("tally", "final_door", "aula_door", "window", "tower", "gpus"):
        path = OUT / f"hub_{name}.png"
        finish(Image.open(path).convert("RGBA")).save(path, optimize=True)


if __name__ == "__main__":
    main()
