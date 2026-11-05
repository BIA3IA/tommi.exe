"""Font pixel assets/fonts/main.{png,toml} → src/generated/font_main.{h,cpp}.

Il TOML elenca, per ogni carattere, il riquadro (x, y, w) nel PNG e l'avanzamento in px;
l'altezza dei riquadri è `cell_height` per tutti. Il PNG può contenere solo pixel bianchi
opachi (inchiostro) o completamente trasparenti.

Formato in flash: per ogni carattere `cell_height` righe da ceil(w/8) byte, bit 7 = colonna
più a sinistra. La tabella dei caratteri è ordinata per codepoint (ricerca binaria).
"""

from __future__ import annotations

import re
import tomllib
from dataclasses import dataclass, field
from pathlib import Path

from PIL import Image

from common import GENERATED_HEADER, BuildError, c_bytes, write_if_changed

FONT_DIR = Path("assets") / "fonts"
NAME = "main"


@dataclass
class Glyph:
    codepoint: int
    x: int
    y: int
    width: int
    advance: int
    rows: list[bytes] = field(default_factory=list)  # una riga per byte-stringa, 1 bpp


@dataclass
class FontData:
    cell_height: int
    line_height: int
    baseline: int
    top: int
    fallback: int
    glyphs: dict[int, Glyph]  # per codepoint, ordinati

    def advance(self, codepoint: int) -> int:
        """Avanzamento di un carattere; i caratteri mancanti valgono come il carattere di riserva."""
        glyph = self.glyphs.get(codepoint) or self.glyphs[self.fallback]
        return glyph.advance


def _glyph_lines(text: str) -> list[int]:
    """Numero di riga (1-based) di ogni `char =` nel TOML, nell'ordine in cui compaiono."""
    return [i + 1 for i, line in enumerate(text.splitlines()) if re.search(r"\bchar\s*=", line)]


def _int(path: Path, line: int | None, table: dict, key: str, minimum: int = 0) -> int:
    value = table.get(key)
    if not isinstance(value, int) or isinstance(value, bool):
        raise BuildError(path, line, f"`{key}` mancante o non intero")
    if value < minimum:
        raise BuildError(path, line, f"`{key}` deve essere almeno {minimum} (è {value})")
    return value


def _single_char(path: Path, line: int | None, value: object, key: str) -> int:
    if not isinstance(value, str) or len(value) != 1:
        raise BuildError(path, line, f"`{key}` deve essere un solo carattere (è {value!r})")
    codepoint = ord(value)
    if codepoint > 0xFFFF:
        raise BuildError(path, line, f"U+{codepoint:X} non supportato: il font arriva fino a U+FFFF")
    return codepoint


def load(root: Path, name: str = NAME) -> FontData:
    """Legge e valida il font; solleva BuildError al primo problema."""
    toml_path = root / FONT_DIR / f"{name}.toml"
    if not toml_path.is_file():
        raise BuildError(toml_path, None, "file del font mancante")
    text = toml_path.read_text(encoding="utf-8")
    try:
        meta = tomllib.loads(text)
    except tomllib.TOMLDecodeError as err:
        match = re.search(r"line (\d+)", str(err))
        raise BuildError(toml_path, int(match.group(1)) if match else None, f"TOML non valido ({err})") from err

    image_name = meta.get("image", f"{name}.png")
    png_path = toml_path.parent / str(image_name)
    if not png_path.is_file():
        raise BuildError(png_path, None, "immagine del font mancante")
    try:
        img = Image.open(png_path)
        img.load()
    except Exception as err:  # noqa: BLE001 - qualsiasi errore di lettura è un errore di contenuto
        raise BuildError(png_path, None, f"PNG non leggibile ({err})") from err
    rgba = img.convert("RGBA")
    img_w, img_h = rgba.size
    pixels = rgba.load()

    cell_height = _int(toml_path, None, meta, "cell_height", 1)
    line_height = _int(toml_path, None, meta, "line_height", 1)
    baseline = _int(toml_path, None, meta, "baseline")
    top = _int(toml_path, None, meta, "top")
    if baseline >= cell_height or top >= cell_height:
        raise BuildError(toml_path, None, "`baseline` e `top` devono stare dentro la cella")
    fallback = _single_char(toml_path, None, meta.get("fallback", "?"), "fallback")

    entries = meta.get("glyphs")
    if not isinstance(entries, list) or not entries:
        raise BuildError(toml_path, None, "lista `glyphs` mancante o vuota")
    lines = _glyph_lines(text)

    glyphs: dict[int, Glyph] = {}
    owner = [[-1] * img_w for _ in range(img_h)]  # quale carattere occupa ogni pixel
    for index, entry in enumerate(entries):
        line = lines[index] if index < len(lines) else None
        if not isinstance(entry, dict):
            raise BuildError(toml_path, line, "ogni elemento di `glyphs` deve essere una tabella")
        cp = _single_char(toml_path, line, entry.get("char"), "char")
        label = f"{chr(cp)!r} (U+{cp:04X})"
        if cp in glyphs:
            raise BuildError(toml_path, line, f"carattere {label} definito due volte")
        x = _int(toml_path, line, entry, "x")
        y = _int(toml_path, line, entry, "y")
        width = _int(toml_path, line, entry, "w", 1)
        advance = entry.get("advance", width + 1)
        if not isinstance(advance, int) or isinstance(advance, bool) or not 0 <= advance <= 255:
            raise BuildError(toml_path, line, f"{label}: `advance` deve essere un intero tra 0 e 255")
        if width > 255:
            raise BuildError(toml_path, line, f"{label}: larghezza {width} oltre il massimo di 255")
        if x + width > img_w or y + cell_height > img_h:
            raise BuildError(
                toml_path,
                line,
                f"{label}: il riquadro ({x},{y}) {width}x{cell_height} esce dall'immagine {img_w}x{img_h}",
            )

        rows = []
        for r in range(cell_height):
            row = bytearray((width + 7) // 8)
            for c in range(width):
                px, py = x + c, y + r
                other = owner[py][px]
                if other >= 0:
                    raise BuildError(
                        toml_path,
                        line,
                        f"{label}: il riquadro si sovrappone a quello di {chr(other)!r} in ({px},{py})",
                    )
                owner[py][px] = cp
                red, green, blue, alpha = pixels[px, py]
                if alpha == 0:
                    continue
                if (red, green, blue, alpha) != (255, 255, 255, 255):
                    raise BuildError(
                        png_path,
                        None,
                        f"pixel ({px},{py}) di {label} è {(red, green, blue, alpha)}: "
                        "sono ammessi solo bianco opaco e trasparente",
                    )
                row[c >> 3] |= 0x80 >> (c & 7)
            rows.append(bytes(row))
        glyphs[cp] = Glyph(cp, x, y, width, advance, rows)

    for py in range(img_h):
        for px in range(img_w):
            if owner[py][px] < 0 and pixels[px, py][3] != 0:
                raise BuildError(png_path, None, f"pixel ({px},{py}) fuori da ogni carattere del TOML")

    if fallback not in glyphs:
        raise BuildError(toml_path, None, f"manca il carattere di riserva {chr(fallback)!r}")

    return FontData(
        cell_height=cell_height,
        line_height=line_height,
        baseline=baseline,
        top=top,
        fallback=fallback,
        glyphs=dict(sorted(glyphs.items())),
    )


def _describe(cp: int) -> str:
    ch = chr(cp)
    if cp <= 0x20 or ch == "\\":  # niente spazi finali né "\" che continuerebbe il commento C++
        return f"U+{cp:04X}"
    return f"U+{cp:04X} {ch}"


def generate(font: FontData, name: str = NAME) -> tuple[str, str]:
    """Restituisce il contenuto di font_<name>.h e font_<name>.cpp."""
    ordered = list(font.glyphs.values())
    bitmap = bytearray()
    table = []
    for glyph in ordered:
        offset = len(bitmap)
        for row in glyph.rows:
            bitmap += row
        table.append(
            f"  {{0x{glyph.codepoint:04X}, {offset}, {glyph.width}, {glyph.advance}}},  // {_describe(glyph.codepoint)}"
        )
    if len(bitmap) > 0xFFFF:
        raise BuildError(FONT_DIR / f"{name}.png", None, "font troppo grande (bitmap oltre 64 KB)")
    fallback_index = [g.codepoint for g in ordered].index(font.fallback)

    header = "\n".join(
        [
            GENERATED_HEADER,
            "#pragma once",
            "",
            "#include <cstdint>",
            "",
            "namespace gen::font {",
            "",
            "struct Glyph {",
            "  uint16_t codepoint;",
            "  uint16_t offset;  // primo byte in kBitmap: kCellHeight righe da (width + 7) / 8 byte",
            "  uint8_t width;    // larghezza del disegno in px (bit 7 = colonna più a sinistra)",
            "  uint8_t advance;  // spostamento orizzontale dopo il carattere",
            "};",
            "",
            f"constexpr int kCellHeight = {font.cell_height};  // righe di ogni carattere",
            f"constexpr int kLineHeight = {font.line_height};  // distanza tra due righe di testo",
            f"constexpr int kBaseline = {font.baseline};  // riga della cella su cui poggiano le lettere",
            f"constexpr int kTop = {font.top};  // riga della cella allineata con l'inizio della riga di testo",
            f"constexpr int kGlyphCount = {len(ordered)};",
            f"constexpr int kFallbackIndex = {fallback_index};  // {_describe(font.fallback)}",
            "",
            "extern const Glyph kGlyphs[kGlyphCount];  // ordinati per codepoint",
            "extern const uint8_t kBitmap[];",
            "",
            "}  // namespace gen::font",
            "",
        ]
    )
    source = "\n".join(
        [
            GENERATED_HEADER,
            f'#include "font_{name}.h"',
            "",
            "namespace gen::font {",
            "",
            "const Glyph kGlyphs[kGlyphCount] = {",
            *table,
            "};",
            "",
            "const uint8_t kBitmap[] = {",
            c_bytes(bytes(bitmap)),
            "};",
            "",
            "}  // namespace gen::font",
            "",
        ]
    )
    return header, source


def build(root: Path, out_dir: Path) -> list[Path]:
    font = load(root)
    header, source = generate(font)
    write_if_changed(out_dir / f"font_{NAME}.h", header)
    write_if_changed(out_dir / f"font_{NAME}.cpp", source)
    return [root / FONT_DIR / f"{NAME}.toml", root / FONT_DIR / f"{NAME}.png"]
