import shutil
from pathlib import Path

import pytest

import audio
from common import BuildError

ROOT = Path(__file__).resolve().parents[2]


def source(tmp_path, text):
    path = tmp_path / "assets/audio/sfx.toml"
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8")
    return path


def compile_generated(out, syntax_check):
    engine = out.parent / "engine"
    engine.mkdir(exist_ok=True)
    shutil.copy(ROOT / "src/engine/synth.h", engine / "synth.h")
    syntax_check(out / "audio.cpp")


def test_build_generates_named_tables_and_valid_cpp(tmp_path, syntax_check):
    path = source(
        tmp_path, '[voices.bia]\nfrequency = 900\nevery = 2\n[sfx.kiss]\nwaveform = "noise"\nend_frequency = 1800\n'
    )
    out = tmp_path / "generated"
    assert audio.build(tmp_path, out) == [path]
    header = (out / "audio.h").read_text()
    cpp = (out / "audio.cpp").read_text()
    assert "const Voice voice_bia;" in header
    assert "find_voice(const char* name)" in header
    assert '{"bia", &voice_bia}' in cpp
    assert "{900, 900, 40, 2, 15, 40, 50}, 20, 2" in cpp
    assert "engine::Waveform::Noise" in cpp
    assert "kVoiceCount = 1" in cpp
    assert "kSfxCount = 1" in cpp
    compile_generated(out, syntax_check)


def test_missing_assets_generate_empty_valid_tables(tmp_path, syntax_check):
    out = tmp_path / "generated"
    assert audio.build(tmp_path, out) == []
    assert "kVoiceCount = 0" in (out / "audio.cpp").read_text()
    compile_generated(out, syntax_check)


def test_triangle_voice_survives_generation(tmp_path, syntax_check):
    path = source(tmp_path, '[voices.cat]\nwaveform = "triangle"\nfrequency = 330\n')
    out = tmp_path / "generated"
    entries = audio.parse_sfx(path)
    assert entries["voices"][0][1]["waveform"] == "triangle"
    audio.build(tmp_path, out)
    cpp = (out / "audio.cpp").read_text()
    assert "const Voice voice_cat = {{330, 330, 40, 2, 15, 40, 50}, 20, 1, engine::Waveform::Triangle}" in cpp
    compile_generated(out, syntax_check)


def test_repository_starting_set(tmp_path, syntax_check):
    audio.build(ROOT, tmp_path / "generated")
    cpp = (tmp_path / "generated/audio.cpp").read_text()
    assert "kVoiceCount = 7" in cpp
    assert "kSfxCount = 8" in cpp
    assert '{"purr", &sfx_purr}' in cpp
    assert '{"apparition", &sfx_apparition}' in cpp
    for name in ("bia", "cat", "system", "observer", "librarian", "clockkeeper", "narrator"):
        assert f'{{"{name}", &voice_{name}}}' in cpp
    compile_generated(tmp_path / "generated", syntax_check)


@pytest.mark.parametrize(
    ("text", "line", "message"),
    [
        ("\n[unknown]\n", 2, "chiave sconosciuta"),
        ("\n\nunknown = 12\n", 3, "chiave sconosciuta"),
        ('[voices."bia"]\nvolume = 128\n', 2, "volume"),
        ('[voices.bia]\n"volume" = 128\n', 2, "volume"),
        ("[voices.bia]\nfrequency = 20\nvariation = 1\n", 3, "variation"),
        ("[voices.bia]\nvolum = 1\n", 2, "chiave sconosciuta: volum"),
        ("[sfx.kiss]\nextra = 1\n", 2, "chiave sconosciuta: extra"),
        ("[voices.bia]\nfrequency = 0\n", 2, "frequency"),
        ("[voices.bia]\nfrequency = 5001\n", 2, "frequency"),
        ("[voices.bia]\nvolume = 128\n", 2, "volume"),
        ("[voices.bia]\nvolume = true\n", 2, "volume"),
        ("[voices.bia]\nfrequency = 440.0\n", 2, "frequency"),
        ("[voices.bia]\nduration = 19\n", 2, "duration"),
        ("[voices.bia]\nduration = 61\n", 2, "duration"),
        ("[voices.bia]\nevery = 0\n", 2, "every"),
        ("[voices.bia]\nvariation = -1\n", 2, "variation"),
        ("[voices.bia]\nvariation = 440\n", 2, "variation"),
        ("[voices.bia]\nduty = 13\n", 2, "duty"),
        ('[voices.bia]\nwaveform = "noise"\n', 2, "pulse o triangle"),
        ('[sfx.kiss]\nwaveform = "sine"\n', 2, "waveform"),
        ("[sfx.kiss]\nend_frequency = 5001\n", 2, "end_frequency"),
        ("[sfx.kiss]\nduration = 0\n", 2, "duration"),
        ("[sfx.kiss]\nattack = 41\n", 2, "attack supera"),
        ("[sfx.kiss]\nrelease = 41\n", 2, "release supera"),
        ("[voices.bia]\nend_frequency = 900\n", 2, "non usano sweep"),
        ("[voices.'bad-name']\n", 1, "nome non valido"),
        ("voices = 12\n", 1, "serve una tabella"),
        ("[voices]\nbia = 12\n", 2, "serve una tabella"),
        ("[voices.bia]\nfrequency = ?\n", 2, "TOML non valido"),
    ],
)
def test_invalid_content_has_file_and_line(tmp_path, text, line, message):
    path = source(tmp_path, text)
    with pytest.raises(BuildError, match=message) as error:
        audio.build(tmp_path, tmp_path / "out")
    assert error.value.path == path
    assert error.value.line == line
    assert f"{path}:{line}:" in str(error.value)


def test_deterministic_output_and_unchanged_mtime(tmp_path):
    source(tmp_path, "[voices.bia]\n[sfx.select]\n")
    out = tmp_path / "generated"
    audio.build(tmp_path, out)
    before = {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in out.iterdir()}
    audio.build(tmp_path, out)
    assert before == {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in out.iterdir()}


def test_invalid_utf8_is_a_located_build_error(tmp_path):
    path = source(tmp_path, "")
    path.write_bytes(b"\xff")
    with pytest.raises(BuildError) as error:
        audio.build(tmp_path, tmp_path / "out")
    assert error.value.path == path
    assert error.value.line == 1


def music_source(tmp_path, text, name="calm"):
    path = tmp_path / f"assets/audio/music/{name}.mus"
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8")
    return path


def test_music_generates_named_tracks_and_valid_cpp(tmp_path, syntax_check):
    path = music_source(tmp_path, "volume = 14\nnotes = [[262, 480], [0, 240]]\n")
    out = tmp_path / "generated"
    assert audio.build(tmp_path, out) == [path]
    cpp = (out / "audio.cpp").read_text()
    assert "{262, 480}" in cpp
    assert "{0, 240}" in cpp
    assert "music_calm = {notes_calm, 2, 14}" in cpp
    assert '{"calm", &music_calm}' in cpp
    assert "kMusicCount = 1" in cpp
    compile_generated(out, syntax_check)


@pytest.mark.parametrize(
    "text",
    [
        "notes = []",
        "notes = [[262, 0]]",
        "notes = [[262, 5001]]",
        "notes = [[19, 100]]",
        "notes = [[5001, 100]]",
        "notes = [[true, 100]]",
        "notes = [[262, 100, 2]]",
        "notes = [[262, 100.0]]",
        "notes = [262]",
        "notes = [[262, 100]]\nvolume = 128",
        "notes = [[262, 100]]\nvolume = true",
        "notes = [[262, 100]]\ntempo = 120",
        "volume = 12",
        "notes = [",
    ],
)
def test_invalid_music_is_rejected(tmp_path, text):
    path = music_source(tmp_path, text)
    with pytest.raises(BuildError) as error:
        audio.build(tmp_path, tmp_path / "generated")
    assert str(path) in str(error.value)


def test_music_rejects_too_many_notes_and_invalid_resource_name(tmp_path):
    music_source(tmp_path, "notes = [" + ",".join("[262,1]" for _ in range(257)) + "]")
    with pytest.raises(BuildError, match="256"):
        audio.build(tmp_path, tmp_path / "generated")
    music_source(tmp_path, "notes = [[262, 100]]", name="not-a-name")
    (tmp_path / "assets/audio/music/calm.mus").unlink()
    with pytest.raises(BuildError, match="nome non valido"):
        audio.build(tmp_path, tmp_path / "generated")
