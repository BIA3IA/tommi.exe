"""Gli occhi del gatto nel buio (prologo e Companion Mode): assets/images/cat_eyes*.png"""

from pathlib import Path

from PIL import Image, ImageDraw

OUT = Path(__file__).resolve().parent.parent / "assets" / "images"
IRIS = (196, 214, 64)
RIM = (112, 128, 28)
PUPIL = (12, 10, 16)
SHINE = (250, 250, 230)


def eyes(open_rows: int) -> Image.Image:
    # Disegnati a metà risoluzione e ingranditi 2×: pixel grossi come il resto del gioco.
    img = Image.new("RGBA", (64, 20), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    for cx in (14, 50):
        top = 10 - open_rows // 2
        d.ellipse([cx - 11, top, cx + 11, top + open_rows], fill=RIM)
        d.ellipse([cx - 10, top + 1, cx + 10, top + open_rows - 1], fill=IRIS)
        if open_rows >= 8:
            d.rectangle([cx - 1, top + 2, cx + 1, top + open_rows - 2], fill=PUPIL)
            d.rectangle([cx + 4, top + 3, cx + 5, top + 4], fill=SHINE)
    return img.resize((128, 40), Image.NEAREST)


def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    eyes(16).save(OUT / "cat_eyes.png")
    eyes(4).save(OUT / "cat_eyes_half.png")


if __name__ == "__main__":
    main()
