import io
import json
import zipfile

from PIL import Image

import import_pixellab as ip

RED = (200, 0, 0, 255)
DARK = (10, 10, 10, 255)


def square(canvas: int, size: int, color=RED) -> Image.Image:
    im = Image.new("RGBA", (canvas, canvas), (0, 0, 0, 0))
    c = canvas // 2
    im.paste(Image.new("RGBA", (size, size), color), (c - size // 2, c - size // 2))
    return im


def make_zip(path, idle: Image.Image, walk: list[Image.Image], idle_down: list[Image.Image] = ()):
    def png(im):
        buf = io.BytesIO()
        im.save(buf, "PNG")
        return buf.getvalue()

    rotations, walking, idling = {}, {}, {}
    with zipfile.ZipFile(path, "w") as z:
        for _, theirs in ip.DIRECTIONS:
            rotations[theirs] = f"Idle/rotations/{theirs}.png"
            z.writestr(rotations[theirs], png(idle))
            for anim, frames, table in (
                ("Walking", walk, walking),
                ("Idle", idle_down if theirs == "south" else [], idling),
            ):
                if not frames:
                    continue
                table[theirs] = []
                for i, im in enumerate(frames):
                    rel = f"Idle/animations/{anim}/{theirs}/frame_{i:03d}.png"
                    table[theirs].append(rel)
                    z.writestr(rel, png(im))
        animations = {name: t for name, t in (("Walking", walking), ("Idle", idling)) if t}
        meta = {"states": [{"frames": {"rotations": rotations, "animations": animations}}]}
        z.writestr("metadata.json", json.dumps(meta))


def test_frames_with_different_canvas_sizes_line_up(tmp_path):
    zip_path = tmp_path / "c.zip"
    make_zip(zip_path, square(128, 30), [square(168, 30), square(168, 30)])

    sheet, info = ip.build_sheet(ip.load_frames(zip_path), 3)

    fw, fh = info["frame"]
    assert (fw, fh) == (10, 10)
    assert sheet.size == (fw * 3, fh * 4)
    first = sheet.crop((0, 0, fw, fh)).tobytes()
    for col in (1, 2):
        assert sheet.crop((col * fw, 0, col * fw + fw, fh)).tobytes() == first
    assert info["animations"] == {"idle": [0], "walk": [1, 2]}


def test_animation_names_are_case_insensitive(tmp_path):
    zip_path = tmp_path / "c.zip"
    make_zip(zip_path, square(128, 30), [square(128, 30)] * 2)
    with zipfile.ZipFile(zip_path) as z:
        files = {n: z.read(n) for n in z.namelist()}
    meta = json.loads(files["metadata.json"])
    frames = meta["states"][0]["frames"]
    frames["animations"] = {"walking": frames["animations"]["Walking"]}
    files["metadata.json"] = json.dumps(meta).encode()
    with zipfile.ZipFile(zip_path, "w") as z:
        for n, data in files.items():
            z.writestr(n, data)
    _, info = ip.build_sheet(ip.load_frames(zip_path), 3)
    assert info["animations"]["walk"] == [1, 2]


def test_still_character_has_one_column(tmp_path):
    zip_path = tmp_path / "npc.zip"
    make_zip(zip_path, square(128, 30), [])
    sheet, info = ip.build_sheet(ip.load_frames(zip_path), 3)
    assert sheet.size == (10, 40)
    assert info["animations"] == {"idle": [0]}


def test_idle_animation_only_on_its_direction(tmp_path):
    zip_path = tmp_path / "cat.zip"
    make_zip(zip_path, square(128, 30), [], idle_down=[square(128, 30)] * 3)
    sheet, info = ip.build_sheet(ip.load_frames(zip_path), 3)
    assert sheet.width == 10 * 4
    assert info["animations"] == {"idle": [0], "idle_down": [1, 2, 3]}


def test_downscale_keeps_majority_color_and_dark_outline():
    im = Image.new("RGBA", (9, 9), RED)
    im.putpixel((0, 0), DARK)  # blocco in alto a sinistra: sul bordo della sagoma
    im.putpixel((4, 4), DARK)  # blocco centrale: interno, vince il colore più frequente
    out = ip.downscale(im, 3)
    assert out.getpixel((1, 1)) == RED
    assert out.getpixel((0, 0)) == DARK


def test_mostly_transparent_block_stays_transparent():
    im = Image.new("RGBA", (3, 3), (0, 0, 0, 0))
    for x in range(3):
        im.putpixel((x, 0), RED)
    assert ip.downscale(im, 3).getpixel((0, 0))[3] == 0
