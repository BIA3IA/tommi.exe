import os
from types import SimpleNamespace

import pytest

import build_assets


OUTPUTS = {
    "images": ("images.h", "images.cpp", "images_check.h"),
    "font": ("font_main.h", "font_main.cpp"),
    "maps": ("maps.h", "maps.cpp"),
    "storyc": ("story.h", "story.cpp"),
    "audio": ("audio.h", "audio.cpp"),
}


@pytest.fixture
def pipeline(tmp_path, monkeypatch):
    scripts = tmp_path / "tools"
    scripts.mkdir()
    for name in OUTPUTS:
        (scripts / f"{name}.py").touch()
    out = tmp_path / "generated"
    calls = []

    def converter(name):
        def build(root, destination):
            calls.append(name)
            for filename in OUTPUTS[name]:
                (destination / filename).write_text(name)

        return SimpleNamespace(build=build)

    monkeypatch.setattr(build_assets, "TOOLS_DIR", scripts)
    monkeypatch.setattr(build_assets, "ROOT", tmp_path)
    monkeypatch.setattr(build_assets, "OUT_DIR", out)
    monkeypatch.setattr(build_assets, "STAMP", out / ".stamp")
    monkeypatch.setattr(build_assets, "WATCHED", [scripts])
    monkeypatch.setattr(build_assets, "importlib", SimpleNamespace(import_module=converter))
    monkeypatch.setattr("sys.argv", ["build_assets.py"])
    return out, scripts, calls


def test_up_to_date_build_keeps_its_outputs(pipeline):
    out, _, calls = pipeline
    assert build_assets.main() == 0
    assert set(p.name for p in out.iterdir()) == {".stamp", *(p for files in OUTPUTS.values() for p in files)}
    calls.clear()
    assert build_assets.main() == 0
    assert calls == []


@pytest.mark.parametrize("missing", [p for files in OUTPUTS.values() for p in files])
def test_missing_output_is_rebuilt_even_with_a_newer_stamp(pipeline, missing):
    out, _, calls = pipeline
    assert build_assets.main() == 0
    stamp_time = build_assets.newest_mtime() + 60
    os.utime(out / ".stamp", (stamp_time, stamp_time))
    (out / missing).unlink()
    calls.clear()
    assert build_assets.main() == 0
    assert (out / missing).is_file()
    assert calls


def test_missing_converter_fails_without_marking_the_build_complete(pipeline, capsys):
    out, scripts, _ = pipeline
    (scripts / "maps.py").unlink()
    assert build_assets.main() == 1
    assert "maps.py" in capsys.readouterr().err
    assert not (out / ".stamp").exists()
