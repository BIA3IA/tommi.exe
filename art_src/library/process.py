"""Stessa pipeline del HUB: alpha binario, nearest-neighbor, 24 colori."""

from pathlib import Path

from PIL import Image, ImageEnhance


ROOT = Path(__file__).resolve().parents[2]
PROPS = {
    "shelf": ((160, 64), (0, 0, 160, 64)),
    "witness": ((32, 32), (1, 1, 30, 31)),
    "ledger_closed": ((32, 32), (1, 1, 30, 31)),
    "ledger_open": ((32, 32), (1, 1, 30, 31)),
    "bookend": ((32, 32), (3, 5, 26, 26)),
    "log": ((32, 32), (2, 2, 28, 28)),
    "note": ((32, 32), (4, 2, 24, 28)),
    "return_slot": ((32, 32), (2, 4, 28, 24)),
    "catalogue": ((32, 64), (1, 1, 30, 63)),
    "cart": ((32, 32), (1, 1, 30, 31)),
    "rug": ((160, 64), (0, 0, 160, 64)),
}

# Righe del leggio rimontate: il foglio passa da 11 a 18 righe pulite, così la lettera
# del font a scala 2 (14 px) ha margine. Si perdono il pinnacolo e parte del collo.
WITNESS_ROWS = [2, 3, 4, 5, 6, 7] + [10] * 18 + [19, 20, 21, 22, 24, 29, 30, 31]


def witness(image):
    paper = image.getpixel((15, 10))
    result = Image.new("RGBA", image.size)
    for y, source in enumerate(WITNESS_ROWS):
        result.paste(image.crop((0, source, 32, source + 1)), (0, y))
    # Carta in tinta unita: il rumore della quantizzazione sporcava i bordi della lettera.
    for y in range(6, 24):
        for x in range(5, 27):
            result.putpixel((x, y), paper)
    return result


def log(image):
    # Sopra resta spazio per LOG, disegnato dal codice; sotto una sola riga di registro.
    paper = image.getpixel((15, 12))
    for y in range(11, 22):
        for x in range(5, 27):
            image.putpixel((x, y), paper)
    return image


def main():
    for name, (size, (x, y, w, h)) in PROPS.items():
        original = f"{name}_v2" if name in {"bookend", "return_slot"} else name
        source = Image.open(ROOT / f"art_src/library/originals/{original}.png").convert("RGBA")
        alpha = source.getchannel("A").point(lambda a: 255 if a >= 128 else 0)
        source.putalpha(alpha)
        source = source.crop(alpha.getbbox()).resize((w, h), Image.Resampling.NEAREST)
        if name == "rug":
            # Il tappeto resta dietro i personaggi, anche con il dialogo aperto.
            source = ImageEnhance.Color(source).enhance(0.65)
            source = ImageEnhance.Brightness(source).enhance(0.75)
        colors = source.convert("RGB").quantize(colors=24, dither=Image.Dither.NONE).convert("RGBA")
        colors.putalpha(source.getchannel("A"))
        result = Image.new("RGBA", size)
        result.paste(colors, (x, y))
        if name in POST:
            result = POST[name](result)
        result.save(ROOT / f"assets/images/library_{name}.png", optimize=True)


POST = {"witness": witness, "log": log}


if __name__ == "__main__":
    main()
