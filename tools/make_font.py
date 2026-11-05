"""Disegna il font originale di TOMMI.exe e lo salva in assets/fonts/main.png + main.toml.

Uso: uv run --project tools python tools/make_font.py

I caratteri sono codificati a mano qui sotto: si modifica questo file e lo si rilancia.
Il PNG e il TOML generati sono quelli letti da tools/font.py durante la build.

Geometria di una cella (12 righe, numerate dall'alto):
  righe 0-1   accenti delle maiuscole (À È É Ì Ò Ù Ü)
  riga  2     vuota; allineata con l'inizio della riga di testo (TOP)
  righe 2-3   accenti delle minuscole (à è é ì ò ù ü)
  righe 3-9   maiuscole, cifre e aste ascendenti (7 px); la riga 9 è la linea di base
  righe 5-9   occhio delle minuscole (5 px)
  righe 10-11 discendenti (g j p q y , ;)
L'interlinea è di 10 px: gli accenti delle maiuscole cadono nelle righe dei discendenti
della riga sopra, che sono quasi sempre vuote.
"""

from __future__ import annotations

from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
OUT_PNG = ROOT / "assets" / "fonts" / "main.png"
OUT_TOML = ROOT / "assets" / "fonts" / "main.toml"

CELL_HEIGHT = 12
LINE_HEIGHT = 10
BASELINE = 9
TOP = 2
BODY_TOP = 3  # riga della cella da cui partono i disegni qui sotto
SHEET_WIDTH = 128

# Ogni carattere: righe separate da spazi, dalla riga 3 della cella in giù ('#' = acceso).
# Le righe mancanti in fondo sono vuote. La larghezza è quella delle righe.
GLYPHS: dict[str, str] = {
    # Maiuscole
    "A": ".###. #...# #...# ##### #...# #...# #...#",
    "B": "####. #...# #...# ####. #...# #...# ####.",
    "C": ".###. #...# #.... #.... #.... #...# .###.",
    "D": "####. #...# #...# #...# #...# #...# ####.",
    "E": "#### #... #... ###. #... #... ####",
    "F": "#### #... #... ###. #... #... #...",
    "G": ".###. #...# #.... #.### #...# #...# .###.",
    "H": "#...# #...# #...# ##### #...# #...# #...#",
    "I": "### .#. .#. .#. .#. .#. ###",
    "J": "..## ...# ...# ...# ...# #..# .##.",
    "K": "#..# #..# #.#. ##.. #.#. #..# #..#",
    "L": "#... #... #... #... #... #... ####",
    "M": "#...# ##.## #.#.# #.#.# #...# #...# #...#",
    "N": "#...# #...# ##..# #.#.# #..## #...# #...#",
    "O": ".###. #...# #...# #...# #...# #...# .###.",
    "P": "####. #...# #...# ####. #.... #.... #....",
    "Q": ".###. #...# #...# #...# #.#.# #..#. .##.#",
    "R": "####. #...# #...# ####. #.#.. #..#. #...#",
    "S": ".###. #...# #.... .###. ....# #...# .###.",
    "T": "##### ..#.. ..#.. ..#.. ..#.. ..#.. ..#..",
    "U": "#...# #...# #...# #...# #...# #...# .###.",
    "V": "#...# #...# #...# #...# .#.#. .#.#. ..#..",
    "W": "#...# #...# #...# #.#.# #.#.# ##.## #...#",
    "X": "#...# #...# .#.#. ..#.. .#.#. #...# #...#",
    "Y": "#...# #...# .#.#. ..#.. ..#.. ..#.. ..#..",
    "Z": "##### ....# ...#. ..#.. .#... #.... #####",
    # Minuscole
    "a": ".... .... .##. ...# .### #..# .###",
    "b": "#... #... ###. #..# #..# #..# ###.",
    "c": ".... .... .### #... #... #... .###",
    "d": "...# ...# .### #..# #..# #..# .###",
    "e": ".... .... .##. #..# #### #... .###",
    "f": ".## #.. ### #.. #.. #.. #..",
    "g": ".... .... .### #..# #..# #..# .### ...# .##.",
    "h": "#... #... ###. #..# #..# #..# #..#",
    "i": "# . # # # # #",
    "j": ".# .. .# .# .# .# .# .# #.",
    "k": "#... #... #..# #.#. ##.. #.#. #..#",
    "l": "#. #. #. #. #. #. .#",
    "m": "..... ..... ####. #.#.# #.#.# #.#.# #.#.#",
    "n": ".... .... ###. #..# #..# #..# #..#",
    "o": ".... .... .##. #..# #..# #..# .##.",
    "p": ".... .... ###. #..# #..# #..# ###. #... #...",
    "q": ".... .... .### #..# #..# #..# .### ...# ...#",
    "r": ".... .... #.## ##.. #... #... #...",
    "s": ".... .... .### #... .##. ...# ###.",
    "t": "... .#. ### .#. .#. .#. ..#",
    "u": ".... .... #..# #..# #..# #..# .###",
    "v": "..... ..... #...# #...# .#.#. .#.#. ..#..",
    "w": "..... ..... #...# #...# #.#.# #.#.# .#.#.",
    "x": "..... ..... #...# .#.#. ..#.. .#.#. #...#",
    "y": ".... .... #..# #..# #..# #..# .### ...# .##.",
    "z": ".... .... #### ..#. .#.. #... ####",
    # Cifre
    "0": ".##. #..# #..# #..# #..# #..# .##.",
    "1": ".#. ##. .#. .#. .#. .#. ###",
    "2": ".##. #..# ...# ..#. .#.. #... ####",
    "3": ".##. #..# ...# .##. ...# #..# .##.",
    "4": "...# ..## .#.# #..# #### ...# ...#",
    "5": "#### #... ###. ...# ...# #..# .##.",
    "6": ".##. #... #... ###. #..# #..# .##.",
    "7": "#### ...# ...# ..#. ..#. .#.. .#..",
    "8": ".##. #..# #..# .##. #..# #..# .##.",
    "9": ".##. #..# #..# .### ...# ...# .##.",
    # Punteggiatura e simboli ASCII
    " ": "... ... ... ... ... ... ...",
    "!": "# # # # # . #",
    '"': "#.# #.#",
    "#": ".#.#. .#.#. ##### .#.#. ##### .#.#. .#.#.",
    "$": "..#.. .#### #.#.. .###. ..#.# ####. ..#..",
    "%": "##... ##..# ...#. ..#.. .#... #..## ...##",
    "&": ".##.. #..#. #.#.. .#... #.#.# #..#. .##.#",
    "'": "# #",
    "(": ".# #. #. #. #. #. .#",
    ")": "#. .# .# .# .# .# #.",
    "*": "..... ..#.. #.#.# .###. #.#.# ..#..",
    "+": "... ... ... .#. ### .#.",
    ",": ".. .. .. .. .. .. .# #.",
    "-": "... ... ... ... ###",
    ".": ". . . . . . #",
    "/": "..# ..# .#. .#. .#. #.. #..",
    ":": ". . . # . . #",
    ";": ".. .. .. .# .. .. .# #.",
    "<": "... ..# .#. #.. .#. ..#",
    "=": ".... .... .... #### .... ####",
    ">": "... #.. .#. ..# .#. #..",
    "?": ".##. #..# ...# ..#. .#.. .... .#..",
    "@": ".###. #...# #.### #.#.# #.### #.... .###.",
    "[": "## #. #. #. #. #. ##",
    "\\": "#.. #.. .#. .#. .#. ..# ..#",
    "]": "## .# .# .# .# .# ##",
    "^": ".#. #.#",
    "_": ".... .... .... .... .... .... .... ####",
    "`": "#. .#",
    "{": "..# .#. .#. #.. .#. .#. ..#",
    "|": "# # # # # # # #",
    "}": "#.. .#. .#. ..# .#. .#. #..",
    "~": "..... ..... ..... .##.# #.##.",
    # Tipografia che si scrive per abitudine (o che l'editor inserisce da solo)
    "–": ".... .... .... .... ####",  # –
    "—": "...... ...... ...... ...... ######",  # —
    "…": "..... ..... ..... ..... ..... ..... #.#.#",  # …
    "‘": ".# #. #.",  # ‘
    "’": ".# .# #.",  # ’
    "“": ".#.# #.#. #.#.",  # “
    "”": ".#.# .#.# #.#.",  # ”
    "♡": "....... .##.##. #..#..# #.....# .#...#. ..#.#.. ...#...",  # ♡
    "→": "..... ..#.. ...#. ##### ...#. ..#..",
    "█": "#### #### #### #### #### #### ####",  # parole censurate dall'Observer
}

# Lettere accentate: lettera di base + segni (colonna, riga della cella).
GRAVE_UPPER = [(1, 0), (2, 1)]
ACUTE_UPPER = [(2, 0), (1, 1)]
GRAVE_LOWER = [(1, 2), (2, 3)]
ACUTE_LOWER = [(2, 2), (1, 3)]

ACCENTED: dict[str, tuple[str, list[tuple[int, int]]]] = {
    "À": ("A", GRAVE_UPPER),
    "È": ("E", GRAVE_UPPER),
    "É": ("E", ACUTE_UPPER),
    "Ì": ("I", [(0, 0), (1, 1)]),
    "Ò": ("O", GRAVE_UPPER),
    "Ù": ("U", GRAVE_UPPER),
    "Ü": ("U", [(1, 1), (3, 1)]),
    "à": ("a", GRAVE_LOWER),
    "è": ("e", GRAVE_LOWER),
    "é": ("e", ACUTE_LOWER),
    "ò": ("o", GRAVE_LOWER),
    "ù": ("u", GRAVE_LOWER),
    "ü": ("u", [(0, 3), (3, 3)]),
}

# ì: senza il puntino della i, con l'asta spostata a destra per far posto all'accento.
DOTLESS_I_GRAVE = ".. .. .# .# .# .# .#"


def parse(char: str, spec: str) -> list[list[bool]]:
    rows = spec.split()
    width = len(rows[0])
    if any(len(r) != width for r in rows):
        raise ValueError(f"{char!r}: righe di lunghezza diversa")
    if BODY_TOP + len(rows) > CELL_HEIGHT:
        raise ValueError(f"{char!r}: troppe righe")
    cell = [[False] * width for _ in range(CELL_HEIGHT)]
    for r, row in enumerate(rows):
        for c, ch in enumerate(row):
            if ch not in ".#":
                raise ValueError(f"{char!r}: carattere {ch!r} non valido")
            cell[BODY_TOP + r][c] = ch == "#"
    return cell


def all_glyphs() -> dict[str, list[list[bool]]]:
    glyphs = {ch: parse(ch, spec) for ch, spec in GLYPHS.items()}
    for ch, (base, marks) in ACCENTED.items():
        cell = [row[:] for row in glyphs[base]]
        for c, r in marks:
            cell[r][c] = True
        glyphs[ch] = cell
    cell = parse("ì", DOTLESS_I_GRAVE)
    cell[2][0] = cell[3][1] = True
    glyphs["ì"] = cell
    return dict(sorted(glyphs.items(), key=lambda item: ord(item[0])))


def toml_string(ch: str) -> str:
    if ch in ('"', "\\"):
        return f'"\\{ch}"'
    return f'"{ch}"'


def main() -> None:
    glyphs = all_glyphs()

    # Impacchetta le celle in righe larghe SHEET_WIDTH, con 1 px di distanza.
    placed = []  # (carattere, x, y, larghezza)
    x = y = 0
    for ch, cell in glyphs.items():
        width = len(cell[0])
        if x + width > SHEET_WIDTH:
            x, y = 0, y + CELL_HEIGHT + 1
        placed.append((ch, x, y, width))
        x += width + 1
    height = y + CELL_HEIGHT

    img = Image.new("RGBA", (SHEET_WIDTH, height), (0, 0, 0, 0))
    for ch, gx, gy, width in placed:
        for r, row in enumerate(glyphs[ch]):
            for c, on in enumerate(row):
                if on:
                    img.putpixel((gx + c, gy + r), (255, 255, 255, 255))
    OUT_PNG.parent.mkdir(parents=True, exist_ok=True)
    img.save(OUT_PNG)

    lines = [
        "# Generato da tools/make_font.py: per cambiare il font modifica quello script e rilancialo.",
        "# Ogni carattere è un riquadro largo w e alto cell_height in main.png, con l'angolo in (x, y).",
        "",
        "image = \"main.png\"",
        f"cell_height = {CELL_HEIGHT}  # righe di ogni carattere",
        f"line_height = {LINE_HEIGHT}  # distanza tra due righe di testo",
        f"baseline = {BASELINE}  # riga della cella su cui poggiano le lettere",
        f"top = {TOP}  # riga della cella allineata con l'inizio della riga di testo",
        "fallback = \"?\"  # usato per i caratteri che il font non ha",
        "",
        "glyphs = [",
    ]
    for ch, gx, gy, width in placed:
        lines.append(
            f"  {{ char = {toml_string(ch)}, x = {gx}, y = {gy}, w = {width}, advance = {width + 1} }},"
            f"  # U+{ord(ch):04X}"
        )
    lines.append("]")
    OUT_TOML.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"{len(placed)} caratteri → {OUT_PNG.relative_to(ROOT)}, {OUT_TOML.relative_to(ROOT)}")


if __name__ == "__main__":
    main()
