"""Importa un personaggio esportato da PixelLab (zip "16-bit", con metadata.json) in assets/sprites/.

Uso: uv run --project tools python tools/import_pixellab.py art_src/pixellab/bia.zip bia [--scale 3]

Gli sprite di PixelLab sono 128×128, troppo grandi per lo schermo 480×320: vengono ridotti di un
fattore intero scegliendo per ogni blocco il colore più frequente (le medie sfocano la pixel art)
e ridando al bordo della sagoma il colore più scuro del blocco, così il contorno non si perde.
Risultato: assets/sprites/<nome>.png (una riga per direzione) e <nome>.toml con le animazioni.
"""

from __future__ import annotations

import argparse
import io
import json
import zipfile
from collections import Counter
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
DIRECTIONS = [("down", "south"), ("right", "east"), ("up", "north"), ("left", "west")]
FRAME_MS = 100


def load_frames(zip_path: Path) -> dict[str, dict[str, list[Image.Image]]]:
    """Per ogni direzione: {"still": [rotazione], "walk": [...], "idle": [...]}."""
    with zipfile.ZipFile(zip_path) as archive:
        meta_name = next(n for n in archive.namelist() if n.endswith("metadata.json"))
        prefix = meta_name[: -len("metadata.json")]
        frames = json.loads(archive.read(meta_name))["states"][0]["frames"]
        # PixelLab non è coerente: a volte "Walking", a volte "walking"; l'idle può chiamarsi "idle_breathing".
        animations = {name.lower(): dirs for name, dirs in frames.get("animations", {}).items()}

        def read(rel: str) -> Image.Image:
            return Image.open(io.BytesIO(archive.read(prefix + rel))).convert("RGBA")

        return {
            ours: {
                "still": [read(frames["rotations"][theirs])],
                "walk": [read(rel) for rel in animations.get("walking", {}).get(theirs, [])],
                "idle": [
                    read(rel)
                    for rel in (animations.get("idle") or animations.get("idle_breathing", {})).get(theirs, [])
                ],
            }
            for ours, theirs in DIRECTIONS
        }


def opaque_bbox(im: Image.Image) -> tuple[int, int, int, int]:
    return im.getchannel("A").point(lambda v: 255 if v == 255 else 0).getbbox()


def common_window(all_frames: list[Image.Image], k: int) -> tuple[int, int, int, int]:
    # Coordinate relative al centro del riquadro (PixelLab allinea i fotogrammi sul centro,
    # anche quando i riquadri hanno dimensioni diverse). Allineate a multipli di k: stessa
    # griglia per tutti i fotogrammi, altrimenti la camminata tremola.
    left = top = 10**9
    right = bottom = -(10**9)
    for im in all_frames:
        cx, cy = im.width // 2, im.height // 2
        x0, y0, x1, y1 = opaque_bbox(im)
        left, top = min(left, x0 - cx), min(top, y0 - cy)
        right, bottom = max(right, x1 - cx), max(bottom, y1 - cy)

    def down(v: int) -> int:
        return (v // k) * k

    def up(v: int) -> int:
        return -((-v) // k) * k

    return down(left), down(top), up(right), up(bottom)


def luminance(c: tuple[int, int, int, int]) -> float:
    return 0.299 * c[0] + 0.587 * c[1] + 0.114 * c[2]


def downscale(im: Image.Image, k: int) -> Image.Image:
    w, h = im.width // k, im.height // k
    src = im.load()
    out = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    dst = out.load()
    blocks: dict[tuple[int, int], list] = {}
    for y in range(h):
        for x in range(w):
            block = [src[x * k + i, y * k + j] for j in range(k) for i in range(k)]
            opaque = [c for c in block if c[3] == 255]
            blocks[x, y] = opaque
            if len(opaque) * 2 >= len(block):
                dst[x, y] = Counter(opaque).most_common(1)[0][0]

    result = out.copy()
    res = result.load()
    for (x, y), opaque in blocks.items():
        if dst[x, y][3] == 0:
            continue
        on_edge = any(
            not (0 <= x + dx < w and 0 <= y + dy < h) or dst[x + dx, y + dy][3] == 0
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))
        )
        if on_edge:
            res[x, y] = min(opaque, key=luminance)
    return result


def build_sheet(frames: dict[str, dict[str, list[Image.Image]]], k: int) -> tuple[Image.Image, dict]:
    rows = [frames[d]["still"] + frames[d]["walk"] + frames[d]["idle"] for d, _ in DIRECTIONS]
    left, top, right, bottom = common_window([im for row in rows for im in row], k)
    fw, fh = (right - left) // k, (bottom - top) // k
    columns = max(len(row) for row in rows)

    sheet = Image.new("RGBA", (fw * columns, fh * len(rows)), (0, 0, 0, 0))
    for r, row in enumerate(rows):
        for c, im in enumerate(row):
            cx, cy = im.width // 2, im.height // 2
            window = im.crop((cx + left, cy + top, cx + right, cy + bottom))
            sheet.alpha_composite(downscale(window, k), (c * fw, r * fh))

    # Colonne: 0 fermo, poi la camminata, poi l'animazione da fermo (di solito solo verso il basso).
    animations: dict[str, list[int]] = {"idle": [0]}
    walk_len = len(frames["down"]["walk"])
    if walk_len:
        animations["walk"] = list(range(1, 1 + walk_len))
    for direction, _ in DIRECTIONS:
        n = len(frames[direction]["idle"])
        if n:
            first = 1 + len(frames[direction]["walk"])
            animations[f"idle_{direction}"] = list(range(first, first + n))

    return sheet, {"frame": (fw, fh), "anchor": (-left // k, fh), "animations": animations}


def write_toml(path: Path, info: dict, command: str) -> None:
    fw, fh = info["frame"]
    ax, ay = info["anchor"]
    lines = [
        f"# {command}",
        f"frame = [{fw}, {fh}]",
        f"anchor = [{ax}, {ay}]",
        "directions = [" + ", ".join(f'"{d}"' for d, _ in DIRECTIONS) + "]",
        f"frame_ms = {FRAME_MS}",
        "",
        "[animations]",
    ]
    lines += [f"{name} = {cols}" for name, cols in info["animations"].items()]
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("zip", type=Path)
    parser.add_argument("name")
    parser.add_argument("--scale", type=int, default=3, help="fattore di riduzione (3: 128 px → ~40 px)")
    args = parser.parse_args()

    sheet, info = build_sheet(load_frames(args.zip), args.scale)
    out_dir = ROOT / "assets" / "sprites"
    sheet.save(out_dir / f"{args.name}.png")
    command = f"tools/import_pixellab.py {args.zip.as_posix()} {args.name} --scale {args.scale}"
    write_toml(out_dir / f"{args.name}.toml", info, command)
    fw, fh = info["frame"]
    print(f"{args.name}: fotogrammi {fw}×{fh}, {sheet.width // fw} colonne, {len(DIRECTIONS)} direzioni")


if __name__ == "__main__":
    main()
