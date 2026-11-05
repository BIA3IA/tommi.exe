from pathlib import Path

import pytest
from PIL import Image

import font
from common import BuildError

ROOT = Path(__file__).resolve().parents[2]

HEADER = """image = "main.png"
cell_height = 3
line_height = 4
baseline = 2
top = 0
fallback = "?"
"""


def make_font(root: Path, glyph_lines: list[str], size=(8, 3), pixels=(), header=HEADER) -> Path:
    """Crea assets/fonts/main.{toml,png} in una cartella di prova."""
    folder = root / "assets" / "fonts"
    folder.mkdir(parents=True, exist_ok=True)
    toml = header + "glyphs = [\n" + "\n".join(f"  {line}," for line in glyph_lines) + "\n]\n"
    (folder / "main.toml").write_text(toml, encoding="utf-8")
    img = Image.new("RGBA", size, (0, 0, 0, 0))
    for xy, color in pixels:
        img.putpixel(xy, color)
    img.save(folder / "main.png")
    return folder


WHITE = (255, 255, 255, 255)
VALID = ['{ char = "?", x = 0, y = 0, w = 2 }', '{ char = "♡", x = 3, y = 0, w = 3, advance = 5 }']


def test_valid_font_is_packed_msb_first_and_sorted(tmp_path):
    make_font(tmp_path, VALID, pixels=[((0, 0), WHITE), ((1, 2), WHITE), ((5, 1), WHITE)])
    data = font.load(tmp_path)

    assert list(data.glyphs) == [ord("?"), 0x2661]
    question = data.glyphs[ord("?")]
    assert question.advance == 3  # w + 1 se non indicato
    assert question.rows == [b"\x80", b"\x00", b"\x40"]
    assert data.glyphs[0x2661].rows == [b"\x00", b"\x20", b"\x00"]
    assert data.advance(ord("Z")) == 3  # carattere mancante → quello di riserva


def test_generated_sources_contain_table_and_metrics(tmp_path):
    make_font(tmp_path, VALID, pixels=[((0, 0), WHITE)])
    out = tmp_path / "out"
    sources = font.build(tmp_path, out)

    header = (out / "font_main.h").read_text()
    source = (out / "font_main.cpp").read_text()
    assert "namespace gen::font" in header
    assert "constexpr int kLineHeight = 4;" in header
    assert "constexpr int kGlyphCount = 2;" in header
    assert "constexpr int kFallbackIndex = 0;" in header
    assert "{0x003F, 0, 2, 3}" in source
    assert "{0x2661, 3, 3, 5}" in source
    assert all(p.exists() for p in sources)


def test_missing_image_is_an_error(tmp_path):
    folder = make_font(tmp_path, VALID)
    (folder / "main.png").unlink()
    with pytest.raises(BuildError, match="immagine del font mancante"):
        font.load(tmp_path)


def test_missing_toml_is_an_error(tmp_path):
    with pytest.raises(BuildError, match="file del font mancante"):
        font.load(tmp_path)


def test_overlapping_boxes_are_rejected_with_line(tmp_path):
    make_font(tmp_path, ['{ char = "?", x = 0, y = 0, w = 3 }', '{ char = "a", x = 2, y = 0, w = 2 }'])
    with pytest.raises(BuildError, match="si sovrappone") as err:
        font.load(tmp_path)
    assert err.value.line == 9  # riga di "a" nel TOML


def test_box_out_of_bounds_is_rejected(tmp_path):
    make_font(tmp_path, ['{ char = "?", x = 6, y = 0, w = 3 }'])
    with pytest.raises(BuildError, match="esce dall'immagine"):
        font.load(tmp_path)


@pytest.mark.parametrize("color", [(255, 0, 0, 255), (255, 255, 255, 128), (10, 10, 10, 255)])
def test_colors_other_than_white_or_transparent_are_rejected(tmp_path, color):
    make_font(tmp_path, VALID, pixels=[((1, 1), color)])
    with pytest.raises(BuildError, match=r"pixel \(1,1\)"):
        font.load(tmp_path)


def test_ink_outside_every_box_is_rejected(tmp_path):
    make_font(tmp_path, VALID, pixels=[((7, 2), WHITE)])
    with pytest.raises(BuildError, match="fuori da ogni carattere"):
        font.load(tmp_path)


def test_duplicate_and_multi_character_entries_are_rejected(tmp_path):
    make_font(tmp_path, ['{ char = "?", x = 0, y = 0, w = 1 }', '{ char = "?", x = 2, y = 0, w = 1 }'])
    with pytest.raises(BuildError, match="due volte"):
        font.load(tmp_path)
    make_font(tmp_path, ['{ char = "ab", x = 0, y = 0, w = 1 }'])
    with pytest.raises(BuildError, match="un solo carattere"):
        font.load(tmp_path)


def test_missing_fallback_is_rejected(tmp_path):
    make_font(tmp_path, ['{ char = "a", x = 0, y = 0, w = 1 }'])
    with pytest.raises(BuildError, match="riserva"):
        font.load(tmp_path)


def test_real_font_has_the_required_characters_and_metrics():
    data = font.load(ROOT)
    required = [chr(c) for c in range(0x20, 0x7F)] + list("àèéìòùÀÈÉÌÒÙÜü♡…’“”")
    missing = [c for c in required if ord(c) not in data.glyphs]
    assert missing == []
    assert data.line_height == 10
    # Una frase tipica deve stare in ~178 px (box con ritratto) con almeno 34 caratteri.
    sentence = "* Ciao! Non pensavo che venissi fin qui."
    assert len(sentence) >= 34, len(sentence)
    assert sum(data.advance(ord(c)) for c in sentence) <= 178


def test_real_font_is_up_to_date_with_make_font():
    import make_font as maker

    glyphs = maker.all_glyphs()
    data = font.load(ROOT)
    assert sorted(ord(c) for c in glyphs) == list(data.glyphs)
    for ch, cell in glyphs.items():
        loaded = data.glyphs[ord(ch)]
        assert loaded.width == len(cell[0]), ch
        for r, row in enumerate(cell):
            bits = [bool(loaded.rows[r][c >> 3] & (0x80 >> (c & 7))) for c in range(loaded.width)]
            assert bits == row, (ch, r)
