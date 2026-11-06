import shutil
import subprocess
import zlib
from pathlib import Path

import pytest
from PIL import Image

import images
from common import BuildError


def save(path: Path, img: Image.Image) -> Path:
    path.parent.mkdir(parents=True, exist_ok=True)
    img.save(path)
    return path


def test_transparent_pixels_get_index_zero_and_colors_are_indexed(tmp_path):
    img = Image.new("RGBA", (2, 2), (0, 0, 0, 0))
    img.putpixel((1, 0), (255, 0, 0, 255))
    img.putpixel((0, 1), (0, 0, 255, 255))
    img.putpixel((1, 1), (255, 0, 0, 255))
    width, height, palette, data = images.convert(save(tmp_path / "a.png", img))

    assert (width, height) == (2, 2)
    assert data[0] == 0
    assert data[1] == data[3] != 0
    assert data[2] not in (0, data[1])
    assert palette[data[1]] == images.rgb565_swapped(255, 0, 0)
    assert palette[data[2]] == images.rgb565_swapped(0, 0, 255)


def test_rgb565_is_byte_swapped():
    # Rosso puro: RGB565 0xF800 → con byte scambiati 0x00F8
    assert images.rgb565_swapped(255, 0, 0) == 0x00F8


def test_semi_transparent_pixel_is_rejected_with_position(tmp_path):
    img = Image.new("RGBA", (4, 4), (0, 0, 0, 0))
    img.putpixel((2, 3), (10, 10, 10, 128))
    with pytest.raises(BuildError, match=r"semitrasparente in \(2,3\)"):
        images.convert(save(tmp_path / "soft.png", img))


def test_too_many_colors_is_rejected(tmp_path):
    img = Image.new("RGBA", (16, 17), (0, 0, 0, 0))
    for i in range(256):
        # 256 colori distinti anche dopo la riduzione a RGB565 (5 bit rosso, 6 verde)
        img.putpixel((i % 16, i // 16), ((i % 32) << 3, (i // 32) << 2, 0, 255))
    with pytest.raises(BuildError, match="256 colori"):
        images.convert(save(tmp_path / "many.png", img))


def test_unreadable_png_is_a_build_error(tmp_path):
    bad = tmp_path / "bad.png"
    bad.write_bytes(b"not a png")
    with pytest.raises(BuildError, match="non leggibile"):
        images.convert(bad)


def test_build_writes_registry_and_valid_cpp(tmp_path):
    save(tmp_path / "assets/sprites/hero.png", Image.new("RGBA", (16, 24), (255, 255, 255, 255)))
    save(tmp_path / "assets/portraits/bia-smile.png", Image.new("RGBA", (32, 32), (0, 0, 0, 0)))
    out = tmp_path / "out"

    sources = images.build(tmp_path, out)

    assert len(sources) == 2
    header = (out / "images.h").read_text()
    source = (out / "images.cpp").read_text()
    assert "extern const Image sprites_hero;" in header
    assert "extern const Image portraits_bia_smile;" in header
    assert '{"portraits/bia-smile", &portraits_bia_smile}' in source

    if shutil.which("g++"):
        subprocess.run(["g++", "-std=c++17", "-fsyntax-only", str(out / "images.cpp")], check=True)


def test_build_without_assets_still_compiles(tmp_path):
    out = tmp_path / "out"
    assert images.build(tmp_path, out) == []
    if shutil.which("g++"):
        subprocess.run(["g++", "-std=c++17", "-fsyntax-only", str(out / "images.cpp")], check=True)


def test_build_is_deterministic(tmp_path):
    img = Image.new("RGBA", (3, 3), (0, 0, 0, 0))
    img.putpixel((1, 1), (12, 34, 56, 255))
    save(tmp_path / "assets/images/dot.png", img)
    images.build(tmp_path, tmp_path / "o1")
    images.build(tmp_path, tmp_path / "o2")
    assert (tmp_path / "o1/images.cpp").read_bytes() == (tmp_path / "o2/images.cpp").read_bytes()


def test_sprite_toml_sets_frame_and_anchor(tmp_path):
    save(tmp_path / "assets/sprites/cat.png", Image.new("RGBA", (42, 96), (0, 0, 0, 255)))
    (tmp_path / "assets/sprites/cat.toml").write_text("frame = [21, 24]\nanchor = [11, 24]\n")
    sources = images.build(tmp_path, tmp_path / "out")
    assert tmp_path / "assets/sprites/cat.toml" in sources
    assert "{42, 96, 21, 24, 11, 24, 100, nullptr, 0," in (tmp_path / "out/images.cpp").read_text()


def test_frame_that_does_not_divide_the_sheet_is_rejected(tmp_path):
    save(tmp_path / "assets/sprites/cat.png", Image.new("RGBA", (40, 96), (0, 0, 0, 255)))
    (tmp_path / "assets/sprites/cat.toml").write_text("frame = [21, 24]\n")
    with pytest.raises(BuildError, match="non divide"):
        images.build(tmp_path, tmp_path / "out")


def test_animations_are_emitted_per_direction(tmp_path):
    save(tmp_path / "assets/sprites/cat.png", Image.new("RGBA", (40, 40), (0, 0, 0, 255)))
    (tmp_path / "assets/sprites/cat.toml").write_text(
        "frame = [10, 10]\nframe_ms = 120\n[animations]\nidle = [0]\nwalk = [1, 2, 3]\nidle_down = [1, 2]\n"
    )
    images.build(tmp_path, tmp_path / "out")
    cpp = (tmp_path / "out/images.cpp").read_text()
    assert '{"idle", -1, 0, 1}, {"walk", -1, 1, 3}, {"idle", 0, 1, 2}' in cpp
    assert "{40, 40, 10, 10, 5, 10, 120, sprites_cat_animations, 3," in cpp


def test_non_consecutive_animation_is_rejected(tmp_path):
    save(tmp_path / "assets/sprites/cat.png", Image.new("RGBA", (40, 40), (0, 0, 0, 255)))
    (tmp_path / "assets/sprites/cat.toml").write_text("frame = [10, 10]\n[animations]\nwalk = [1, 3]\n")
    with pytest.raises(BuildError, match="consecutivi"):
        images.build(tmp_path, tmp_path / "out")


def decode_frame(stream: bytes, offset: int, fw: int, fh: int) -> list[int]:
    spans = stream[offset : offset + 2 * fh]
    src = offset + 2 * fh
    pixels = []
    for y in range(fh):
        start, length = spans[2 * y], spans[2 * y + 1]
        pixels += [0] * start + list(stream[src : src + length]) + [0] * (fw - start - length)
        src += length
    return pixels


def test_sheet_frames_round_trip_and_identical_frames_are_shared(tmp_path):
    img = Image.new("RGBA", (30, 8), (0, 0, 0, 0))
    for c in (0, 2):  # il primo e il terzo fotogramma sono uguali
        img.putpixel((c * 10 + 3, 1), (255, 0, 0, 255))
        img.putpixel((c * 10 + 7, 1), (0, 255, 0, 255))
        img.putpixel((c * 10 + 5, 6), (0, 0, 255, 255))
    img.putpixel((19, 7), (255, 255, 0, 255))
    width, height, _, data = images.convert(save(tmp_path / "s.png", img))

    stream, offsets = images.encode_frames(tmp_path / "s.png", width, height, data, 10, 8)

    assert offsets[0] == offsets[2] != offsets[1]
    for c, offset in enumerate(offsets):
        expected = [data[y * width + c * 10 + x] for y in range(8) for x in range(10)]
        assert decode_frame(stream, offset, 10, 8) == expected
    # Fotogramma 0: tratti di 5 e 1 pixel invece di 80 byte.
    assert offsets[1] == 2 * 8 + 6


def test_frame_wider_than_255_is_rejected(tmp_path):
    with pytest.raises(BuildError, match="largo 256"):
        images.encode_frames(tmp_path / "w.png", 256, 1, bytes(256), 256, 1)


def test_sheet_is_emitted_with_frames_and_crc_check(tmp_path):
    img = Image.new("RGBA", (4, 2), (0, 0, 0, 0))
    img.putpixel((0, 0), (255, 0, 0, 255))
    save(tmp_path / "assets/sprites/dot.png", img)
    (tmp_path / "assets/sprites/dot.toml").write_text("frame = [2, 2]\n")
    out = tmp_path / "out"
    images.build(tmp_path, out)

    cpp = (out / "images.cpp").read_text()
    assert "static const uint32_t sprites_dot_frames[] = {0, 5};" in cpp
    assert "sprites_dot_palette, sprites_dot_pixels, sprites_dot_frames};" in cpp
    red = images.rgb565_swapped(255, 0, 0)
    lit = zlib.crc32(bytes((1, red & 0xFF, red >> 8, 0, 0, 0)))
    mirrored = zlib.crc32(bytes((0, 1, red & 0xFF, red >> 8, 0, 0)))
    check = (out / "images_check.h").read_text()
    assert f"{{&sprites_dot, 0, 0, 0x{lit:08X}, 0x{mirrored:08X}}}," in check
    assert "kFrameCount = 2;" in check
    if shutil.which("g++"):
        subprocess.run(["g++", "-std=c++17", "-fsyntax-only", "-x", "c++", str(out / "images_check.h")], check=True)
