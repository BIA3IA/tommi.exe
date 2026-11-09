"""assets/<categoria>/*.png → src/generated/images.{h,cpp}

Un byte per pixel, palette RGB565 con i byte già scambiati come li vuole il canvas.
I fogli di sprite (PNG con .toml) tengono di ogni riga di fotogramma solo il tratto tra il primo e
l'ultimo pixel opaco: più di metà del foglio è trasparente. images_check.h ha il CRC atteso di ogni
fotogramma, per i test.
"portraits/bia_smile.png" diventa gen::img::portraits_bia_smile, cercabile anche per nome.
"""

from __future__ import annotations

import tomllib
import zlib
from pathlib import Path

from PIL import Image

from common import GENERATED_HEADER, BuildError, c_bytes, c_identifier, c_string, c_u16, write_if_changed

CATEGORIES = ["sprites", "portraits", "images", "tilesets"]
MAX_COLORS = 255  # l'indice 0 è la trasparenza


def rgb565_swapped(r: int, g: int, b: int) -> int:
    value = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
    return ((value & 0xFF) << 8) | (value >> 8)


def convert(path: Path) -> tuple[int, int, list[int], bytes]:
    try:
        img = Image.open(path)
        img.load()
    except Exception as err:
        raise BuildError(path, None, f"PNG non leggibile ({err})") from err

    rgba = img.convert("RGBA")
    width, height = rgba.size
    raw = rgba.tobytes()
    alpha = raw[3::4]

    if partial := alpha.translate(None, b"\x00\xff"):
        # Il primo byte rimasto è il primo pixel semitrasparente, quindi la sua prima occorrenza.
        i = alpha.index(partial[0])
        raise BuildError(
            path,
            None,
            f"pixel semitrasparente in ({i % width},{i // width}) (alpha {partial[0]}): ogni pixel deve essere opaco o "
            "completamente trasparente. Ripulisci l'immagine (bordi sfumati?).",
        )

    pixels = list(zip(raw[0::4], raw[1::4], raw[2::4], alpha, strict=True))
    distinct = set(pixels)
    color_of = {p: rgb565_swapped(*p[:3]) for p in distinct if p[3] == 255}
    colors = sorted(set(color_of.values()))
    if len(colors) > MAX_COLORS:
        raise BuildError(path, None, f"{len(colors)} colori: il massimo è {MAX_COLORS} (riduci la palette)")

    palette = [0, *colors]
    index_of = {c: i + 1 for i, c in enumerate(colors)}
    index_of_pixel = {p: index_of[color_of[p]] if p in color_of else 0 for p in distinct}
    data = bytes(map(index_of_pixel.__getitem__, pixels))
    return width, height, palette, data


DIRECTIONS = ["down", "right", "up", "left"]


def sprite_meta(png: Path, width: int, height: int) -> dict:
    """Fotogramma, piedi e animazioni dal .toml accanto al PNG; senza .toml l'immagine è un fotogramma solo."""
    meta_path = png.with_suffix(".toml")
    meta = {"frame": (width, height), "anchor": (width // 2, height), "frame_ms": 100, "animations": []}
    if not meta_path.exists():
        return meta
    try:
        raw = tomllib.loads(meta_path.read_text(encoding="utf-8"))
        fw, fh = raw["frame"]
        ax, ay = raw.get("anchor", (fw // 2, fh))
        frame_ms = int(raw.get("frame_ms", 100))
        animations = raw.get("animations", {})
    except (tomllib.TOMLDecodeError, KeyError, ValueError, TypeError) as err:
        raise BuildError(meta_path, None, f"frame/anchor non validi ({err})") from err
    if fw <= 0 or fh <= 0 or width % fw or height % fh:
        raise BuildError(meta_path, None, f"il fotogramma {fw}×{fh} non divide l'immagine {width}×{height}")

    rows = []
    for name, frames in animations.items():
        # "walk" vale per tutte le direzioni, "idle_down" solo per la riga di "down".
        base, _, direction = name.rpartition("_")
        row = DIRECTIONS.index(direction) if base and direction in DIRECTIONS else -1
        if row < 0:
            base = name
        if not frames or frames != list(range(frames[0], frames[0] + len(frames))):
            raise BuildError(meta_path, None, f"animazione {name}: i fotogrammi devono essere consecutivi")
        if frames[-1] >= width // fw or row >= height // fh:
            raise BuildError(meta_path, None, f"animazione {name}: esce dal foglio")
        rows.append((base, row, frames[0], len(frames)))
    meta.update(frame=(fw, fh), anchor=(ax, ay), frame_ms=frame_ms, animations=rows)
    return meta


def encode_frames(path: Path, width: int, height: int, data: bytes, fw: int, fh: int) -> tuple[bytes, list[int]]:
    """Per fotogramma: fh coppie (inizio, lunghezza) del tratto opaco di ogni riga, poi i pixel dei tratti.

    I fotogrammi identici (la posa ferma ripetuta nell'animazione) condividono gli stessi byte.
    """
    if fw > 255:
        raise BuildError(path, None, f"fotogramma largo {fw}: il massimo è 255")
    stream = bytearray()
    offsets: list[int] = []
    seen: dict[bytes, int] = {}
    for r in range(height // fh):
        for c in range(width // fw):
            spans, body = bytearray(), bytearray()
            for y in range(fh):
                start = (r * fh + y) * width + c * fw
                row = data[start : start + fw]
                opaque = [i for i, v in enumerate(row) if v]
                first, end = (opaque[0], opaque[-1] + 1) if opaque else (0, 0)
                spans += bytes((first, end - first))
                body += row[first:end]
            frame = bytes(spans + body)
            if frame not in seen:
                seen[frame] = len(stream)
                stream += frame
            offsets.append(seen[frame])
    return bytes(stream), offsets


def frame_crc(palette: list[int], data: bytes, width: int, x0: int, y0: int, fw: int, fh: int, flip: bool) -> int:
    """CRC32 del fotogramma come appare a schermo: 0 per un pixel trasparente, 1 + colore little-endian per uno opaco."""
    code = [b"\0"] + [bytes((1, c & 0xFF, c >> 8)) for c in palette[1:]]
    crc = 0
    for y in range(fh):
        row = data[(y0 + y) * width + x0 : (y0 + y) * width + x0 + fw]
        if flip:
            row = row[::-1]
        crc = zlib.crc32(b"".join(map(code.__getitem__, row)), crc)
    return crc


def build(root: Path, out_dir: Path) -> list[Path]:
    sources: list[Path] = []
    entries = []
    for category in CATEGORIES:
        folder = root / "assets" / category
        if not folder.is_dir():
            continue
        for path in sorted(folder.glob("*.png")):
            sources.append(path)
            width, height, palette, data = convert(path)
            meta = sprite_meta(path, width, height)
            meta["sheet"] = path.with_suffix(".toml").exists()
            if meta["sheet"]:
                sources.append(path.with_suffix(".toml"))
                fw, fh = meta["frame"]
                meta["crcs"] = [
                    (c, r, *(frame_crc(palette, data, width, c * fw, r * fh, fw, fh, flip) for flip in (False, True)))
                    for r in range(height // fh)
                    for c in range(width // fw)
                ]
            name = f"{category}/{path.stem}"
            entries.append((name, c_identifier(f"{category}_{path.stem}"), width, height, meta, palette, data))

    header = [
        GENERATED_HEADER,
        "#pragma once\n",
        "#include <cstddef>\n#include <cstdint>\n",
        "namespace gen::img {\n",
        "struct Animation {",
        "  const char* name;",
        "  int8_t row;  // -1: tutte le direzioni",
        "  uint8_t first;",
        "  uint8_t count;",
        "};\n",
        "struct Image {",
        "  uint16_t width;",
        "  uint16_t height;",
        "  uint16_t frame_w;",
        "  uint16_t frame_h;",
        "  int16_t anchor_x;  // piedi, dentro il fotogramma",
        "  int16_t anchor_y;",
        "  uint16_t frame_ms;",
        "  const Animation* animations;",
        "  uint8_t animation_count;",
        "  const uint16_t* palette;",
        "  const uint8_t* pixels;  // con frames: i fotogrammi a tratti, vedi tools/images.py",
        "  const uint32_t* frames = nullptr;  // fogli di sprite: inizio di ogni fotogramma in pixels",
        "};\n",
        "struct NamedImage {",
        "  const char* name;",
        "  const Image* image;",
        "};\n",
    ]
    for _, symbol, *_ in entries:
        header.append(f"extern const Image {symbol};")
    header += [
        "",
        "extern const NamedImage kAll[];",
        "extern const size_t kCount;",
        "",
        "const Image* find(const char* name);",
        "\n}  // namespace gen::img\n",
    ]

    source = [GENERATED_HEADER, '#include "images.h"\n', "#include <cstring>\n", "namespace gen::img {\n"]
    checks = []
    for name, symbol, width, height, meta, palette, data in entries:
        (fw, fh), (ax, ay) = meta["frame"], meta["anchor"]
        frames_ref = "nullptr"
        if meta["sheet"]:
            data, offsets = encode_frames(root / "assets" / f"{name}.png", width, height, data, fw, fh)
            source.append(f"static const uint32_t {symbol}_frames[] = {{{', '.join(map(str, offsets))}}};")
            frames_ref = f"{symbol}_frames"
            checks.append((symbol, meta["crcs"]))
        anims = meta["animations"]
        anim_ref = "nullptr"
        if anims:
            rows = ", ".join(f"{{{c_string(n)}, {r}, {f}, {c}}}" for n, r, f, c in anims)
            source.append(f"static const Animation {symbol}_animations[] = {{{rows}}};")
            anim_ref = f"{symbol}_animations"
        source += [
            f"static const uint16_t {symbol}_palette[] = {{\n{c_u16(palette)}\n}};",
            f"static const uint8_t {symbol}_pixels[] = {{\n{c_bytes(data)}\n}};",
            (
                f"const Image {symbol} = {{{width}, {height}, {fw}, {fh}, {ax}, {ay}, {meta['frame_ms']}, "
                f"{anim_ref}, {len(anims)}, {symbol}_palette, {symbol}_pixels, {frames_ref}}};\n"
            ),
        ]
    source.append("const NamedImage kAll[] = {")
    for name, symbol, *_ in entries:
        source.append(f"  {{{c_string(name)}, &{symbol}}},")
    source.append("  {nullptr, nullptr},  // evita un array vuoto")
    source += [
        "};",
        f"const size_t kCount = {len(entries)};\n",
        "const Image* find(const char* name) {",
        "  for (size_t i = 0; i < kCount; ++i) {",
        "    if (std::strcmp(kAll[i].name, name) == 0) return kAll[i].image;",
        "  }",
        "  return nullptr;",
        "}\n",
        "}  // namespace gen::img\n",
    ]

    check = [
        GENERATED_HEADER,
        "#pragma once\n",
        '#include "images.h"\n',
        "namespace gen::img::check {\n",
        "struct FrameCrc {",
        "  const Image* sheet;",
        "  uint8_t column;",
        "  uint8_t row;",
        "  uint32_t crc;",
        "  uint32_t crc_flipped;",
        "};\n",
        "inline const FrameCrc kFrames[] = {",
    ]
    for symbol, crcs in checks:
        check += [f"  {{&{symbol}, {c}, {r}, 0x{a:08X}, 0x{b:08X}}}," for c, r, a, b in crcs]
    check += [
        "  {nullptr, 0, 0, 0, 0},  // evita un array vuoto",
        "};",
        f"inline constexpr size_t kFrameCount = {sum(len(c) for _, c in checks)};",
        "\n}  // namespace gen::img::check\n",
    ]

    write_if_changed(out_dir / "images.h", "\n".join(header))
    write_if_changed(out_dir / "images.cpp", "\n".join(source))
    write_if_changed(out_dir / "images_check.h", "\n".join(check))
    return sources
