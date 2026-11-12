import re
from pathlib import Path

import pytest

import storyc
from common import BuildError, c_string

DEFS = """[flags]
bool = ["owned", "ready"]
counter = ["errors"]

[speakers.CAT]
portrait = "cat"
voice = "cat"
speed = 2
led = "#a040ff"

[speakers.SYSTEM]
voice = "system"
asterisk = false
show_name = true

[items]
owned = { image = "drawing", name = "SMALL CAT DRAWING" }
"""


def put(root: Path, name: str, text: str = "") -> Path:
    path = root / name
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8")
    return path


@pytest.fixture
def project(tmp_path):
    put(tmp_path, "story/defs.toml", DEFS)
    for asset in (
        "portraits/cat_neutral.png",
        "portraits/cat_smile.png",
        "images/drawing.png",
        "maps/HUB.tmj",
        "audio/music/library.mus",
    ):
        put(tmp_path, f"assets/{asset}")
    put(tmp_path, "assets/audio/sfx.toml", "[voices.cat]\n[voices.system]\n[sfx.kiss]\n")
    return tmp_path


def compile_story(root: Path, script: str):
    put(root, "story/main.story", script)
    out = root / "generated"
    dependencies = storyc.build(root, out)
    return (out / "story.h").read_text(), (out / "story.cpp").read_text(), dependencies


def code(cpp: str) -> list[int]:
    body = cpp.split("const uint16_t kCode[] = {", 1)[1].split("};", 1)[0]
    return [int(word, 16) for word in re.findall(r"0x[0-9A-F]{4}", body)]


def assert_error(root: Path, script: str, line: int, message: str):
    path = put(root, "story/main.story", script)
    with pytest.raises(BuildError, match=message) as caught:
        storyc.build(root, root / "generated")
    assert caught.value.path == path
    assert caught.value.line == line
    assert str(caught.value).startswith(f"{path}:{line}:")


def test_tiny_bytecode_is_stable(tmp_path):
    put(tmp_path, "story/defs.toml", '[flags]\nbool = ["ready"]\ncounter = ["errors"]\n')
    header, cpp, _ = compile_story(
        tmp_path, "@boot\n: Ciao ♡\nset ready\nif ready -> done\ninc errors\ngoto boot\n@done\nend\n"
    )
    assert code(cpp) == [1, 65535, 65535, 0, 3, 0, 7, 0, 1, 14, 5, 0, 9, 0, 12]
    assert "L_boot = 0," in header
    assert "L_done = 14," in header
    assert "F_ready = 0," in header
    assert "C_errors = 0," in header
    assert '"Ciao \\342\\231\\241"' in cpp
    assert '{"boot", 0}' in cpp
    assert '{"done", 14}' in cpp


def test_choice_encoding(tmp_path):
    put(tmp_path, "story/defs.toml", '[flags]\nbool = ["ready"]\n')
    _, cpp, _ = compile_story(
        tmp_path,
        '@start\nchoice\n  "Yes" -> end [if ready]\n  "No" -> start [if not ready]\n  "Maybe" -> end\n@end\nend\n',
    )
    assert code(cpp) == [2, 3, 0, 14, 1, 0, 1, 0, 2, 0, 2, 14, 0, 65535, 12]


FULL_SCRIPT = """# Solo le righe di commento sono commenti.
@boot
CAT: * Ciao {CAT_NAME}! {p:400}{s:2}{shake}♡{/shake} led #ff0000
CAT[smile]: è un gatto.
SYSTEM: Initializing...
: Narration.
set ready
clear ready
inc errors
reset errors
if ready -> done
if not ready -> done
if errors == 0 -> done
if errors != 1 -> done
if errors < 2 -> done
if errors <= 3 -> done
if errors > 4 -> done
if errors >= 5 -> done
choice
  "Yes" -> done [if ready]
  "Not now" -> boot [if not ready]
  "Ask {CAT_NAME}" -> sub
@after_choice
call sub
wait 500
fade out
fade in
room HUB entry
move CAT to entry
walk BIA to entry
move BIA -2 +3
face CAT left
face CAT up
face CAT down
face CAT right
show actor BIA
hide actor BIA
show image drawing -120 40
hide image
music library
music stop
sfx kiss
led #fF1234
led off
give owned
checkpoint
special name_entry
goto done
@sub
: Subroutine
return
@done
end
"""


def test_every_opcode_and_tables(project):
    header, cpp, dependencies = compile_story(project, FULL_SCRIPT)
    words = code(cpp)
    widths = {
        1: 3,
        3: 1,
        4: 1,
        5: 1,
        6: 1,
        7: 3,
        8: 4,
        9: 1,
        10: 1,
        11: 0,
        12: 0,
        13: 1,
        14: 1,
        15: 2,
        16: 2,
        17: 3,
        18: 2,
        19: 1,
        20: 1,
        21: 3,
        22: 0,
        23: 1,
        24: 1,
        25: 3,
        26: 1,
        27: 0,
        28: 1,
        29: 2,
    }
    instructions = []
    index = 0
    while index < len(words):
        op = words[index]
        width = 1 + words[index + 1] * 4 if op == 2 else widths[op]
        instructions.append((op, words[index + 1 : index + 1 + width]))
        index += 1 + width
    assert index == len(words)
    assert {op for op, _ in instructions} == set(range(1, 30))
    assert [operands[1:3] for op, operands in instructions if op == 8] == [[i, i] for i in range(6)]
    assert [operands[-1] for op, operands in instructions if op == 18] == [2, 0, 1, 3]
    assert [65534, 3] in [operands[1:] for op, operands in instructions if op == 17]
    assert [255, 18, 52] in [operands for op, operands in instructions if op == 25]
    assert [0, 0, 0] in [operands for op, operands in instructions if op == 25]
    assert [65535] in [operands for op, operands in instructions if op == 23]
    assert "enum class Op : uint16_t" in header
    assert "int32_t led;" in header
    assert '"* Ciao {CAT_NAME}! {p:400}{s:2}{shake}\\342\\231\\241{/shake} led #ff0000"' in cpp
    assert "2, true, false, 10502399}" in cpp
    assert "1, false, true, -1}" in cpp
    assert '"SMALL CAT DRAWING"' in cpp
    assert "F_owned = 0," in header and "F_ready = 1," in header
    assert dependencies == sorted(set(dependencies))
    assert set(dependencies) == {
        project / p
        for p in (
            "story/defs.toml",
            "story/main.story",
            "assets/portraits/cat_neutral.png",
            "assets/portraits/cat_smile.png",
            "assets/images/drawing.png",
            "assets/maps/HUB.tmj",
            "assets/audio/music/library.mus",
            "assets/audio/sfx.toml",
        )
    }


@pytest.mark.parametrize(
    ("script", "line", "message"),
    [
        ("goto missing", 1, "etichetta sconosciuta"),
        ("call missing", 1, "etichetta sconosciuta"),
        ("if ready -> missing", 1, "etichetta sconosciuta"),
        ('choice\n  "Yes" -> missing\n  "No" -> no\n@no\nend', 2, "etichetta sconosciuta"),
        ("@same\n@same", 2, "etichetta duplicata"),
        ("ALIEN: Boo", 1, "speaker non dichiarato"),
        ("SYSTEM[smile]: Boo", 1, "senza portrait"),
        ("CAT[angry]: Boo", 1, "risorsa inesistente"),
        ("set missing", 1, "flag non dichiarato"),
        ("clear missing", 1, "flag non dichiarato"),
        ("inc missing", 1, "counter non dichiarato"),
        ("reset missing", 1, "counter non dichiarato"),
        ("set errors", 1, "flag non dichiarato"),
        ("clear errors", 1, "flag non dichiarato"),
        ("inc ready", 1, "counter non dichiarato"),
        ("reset ready", 1, "counter non dichiarato"),
        ("if errors -> end\n@end", 1, "flag non dichiarato"),
        ("if not errors -> end\n@end", 1, "flag non dichiarato"),
        ("if ready >= 2 -> end\n@end", 1, "counter non dichiarato"),
        ("give missing", 1, "item non dichiarato"),
        ("room NOWHERE entry", 1, "risorsa inesistente"),
        ("show image missing 0 0", 1, "risorsa inesistente"),
        ("music missing", 1, "risorsa inesistente"),
        ("sfx missing", 1, "sfx non dichiarato"),
        ("choice", 1, "da 2 a 8"),
        ('choice\n  "One" -> end\n@end', 1, "da 2 a 8"),
        ("choice\n" + '  "One" -> end\n' * 9 + "@end", 1, "da 2 a 8"),
        ('choice\n  "One" -> end [if errors]\n  "Two" -> end\n@end', 2, "flag non dichiarato"),
        ('choice\n  "One" -> end [if not missing]\n  "Two" -> end\n@end', 2, "flag non dichiarato"),
        ('choice\n  "One" -> end\n   "Two" -> end\n@end', 3, "rientro incoerente"),
        ('choice\n  "One" => end\n  "Two" -> end\n@end', 2, "opzione choice malformata"),
        ('"One" -> end', 1, "istruzione malformata"),
        ("wait -1", 1, "istruzione malformata"),
        ("face CAT diagonal", 1, "istruzione malformata"),
        ("led #red", 1, "istruzione malformata"),
        ("wait 10 # trailing", 1, "istruzione malformata"),
        ("mystery ready", 1, "istruzione malformata"),
        ("wait 65536", 1, "numero fuori intervallo"),
        ("if errors == 256 -> end\n@end", 1, "numero fuori intervallo"),
        ("move CAT -32769 0", 1, "numero fuori intervallo"),
        ("show image drawing 32768 0", 1, "numero fuori intervallo"),
        ("@a-b\n@a_b", 2, "identificatore C[+][+] ambiguo"),
    ],
)
def test_script_errors(project, script, line, message):
    assert_error(project, script, line, message)


@pytest.mark.parametrize("terminal", ["goto done", "end", "return"])
def test_unreachable(project, terminal):
    assert_error(project, terminal + "\n\n # ignored\nwait 1\n@done", 4, "irraggiungibile")


def test_label_restores_reachability_and_call_returns(project):
    compile_story(project, "goto later\n@later\nend\n@sub\nreturn\n@entry\ncall sub\ncheckpoint\nend")


@pytest.mark.parametrize(
    "body",
    [
        "{unknown}",
        "{p:no}",
        "{s:0}",
        "{p:65536}",
        "{shake}open",
        "{/shake}",
        "{shake}{shake}nested{/shake}{/shake}",
        "{unfinished",
        "stray}",
        "{{CAT_NAME}}",
        "nul\0byte",
        "{p:" + "9" * 5000 + "}",
    ],
)
def test_inline_errors(project, body):
    assert_error(project, "# comment\nCAT: " + body, 2, "inline|shake|NUL|numero fuori intervallo")


def test_inline_text_and_hash_are_preserved(project):
    text = "* È {CAT_NAME}: {p:0}{p:65535}{s:1}{shake}hi{/shake} #comment?"
    _, cpp, _ = compile_story(project, "   # actual comment\nCAT: " + text)
    assert c_string(text) in cpp


def test_choice_quotes_backslashes_comments_and_inline(project):
    _, cpp, _ = compile_story(
        project, '@end\nchoice\n  "Say \\"yes\\" # {CAT_NAME}" -> end\n\n  # comment\n  "A \\\\ B" -> end\n'
    )
    assert 'Say \\"yes\\" # {CAT_NAME}' in cpp
    assert '"A \\\\ B"' in cpp
    assert_error(project, 'choice\n  "{invalid}" -> end\n  "Two" -> end\n@end', 2, "inline sconosciuto")


def test_warning_threshold_uses_worst_case_name_and_removes_commands(project, capsys):
    compile_story(project, ": " + "a" * 92 + "{p:400}{CAT_NAME}{shake}{/shake}{s:2}")
    assert capsys.readouterr().err == ""
    compile_story(project, "# comment\n: " + "a" * 93 + "{p:400}{CAT_NAME}")
    warning = capsys.readouterr().err
    assert f"{project / 'story/main.story'}:2: warning:" in warning
    assert "34" in warning


@pytest.mark.parametrize(
    ("defs", "line", "message"),
    [
        ('[speakers.CAT]\nvoice = "missing"', 2, "voices non dichiarato"),
        ('[speakers.CAT]\nportrait = "missing"', 2, "risorsa inesistente"),
        ("[speakers.CAT]\nspeed = 0", 2, "speed"),
        ("[speakers.CAT]\nspeed = true", 2, "speed"),
        ('[speakers.CAT]\nasterisk = "yes"', 2, "booleano"),
        ("[speakers.CAT]\nshow_name = 1", 2, "booleano"),
        ('[speakers.CAT]\nled = "red"', 2, "#rrggbb"),
        ('[flags]\nbool = ["a", "a"]', 2, "duplicato"),
        ('[flags]\ncounter = ["a", "a"]', 2, "duplicato"),
        ('[flags]\nbool = ["a"]\ncounter = ["a"]', 3, "omonimi"),
        ('[flags]\nbool = ["a-b", "a_b"]', 2, "ambiguo"),
        ("[flags]\nbool = [1]", 2, "nome non valido"),
        ('[flags]\nbool = "a"', 2, "lista"),
        ("speakers = []", 1, "tabella"),
        ('[items]\nowned = {image="missing", name="Missing"}', 2, "risorsa inesistente"),
        ('[items]\nowned = {image="drawing", name="Drawing"}', 2, "flag non dichiarato"),
        ('[items]\nowned = {image="drawing"}', 2, "item.name"),
        ("[items]\nowned = 3", 2, "tabella"),
        ("[speakers]\nCAT = 3", 2, "tabella"),
        ("[flags]\nbool = [", 2, "Invalid"),
    ],
)
def test_definition_errors(project, defs, line, message):
    path = put(project, "story/defs.toml", defs)
    with pytest.raises(BuildError, match=message) as caught:
        storyc.build(project, project / "generated")
    assert caught.value.path == path
    assert caught.value.line == line


def test_missing_voice_catalog(project):
    (project / "assets/audio/sfx.toml").unlink()
    path = project / "story/defs.toml"
    with pytest.raises(BuildError, match="voices non dichiarato") as caught:
        storyc.build(project, project / "generated")
    assert caught.value.path == path and caught.value.line == 7


def test_missing_sfx_catalog_in_script(tmp_path):
    assert_error(tmp_path, "sfx unknown", 1, "sfx non dichiarato")


def test_default_portrait_expression(project):
    config = put(project, "assets/portraits/portraits.toml", '[portraits.cat]\ndefault = "smile"\n')
    _, cpp, dependencies = compile_story(project, "CAT: Ciao\nCAT[neutral]: Again\n")
    assert config in dependencies
    assert '"smile"' in cpp
    # Il ritratto predefinito è risolto anche quando non ci sono battute.
    put(project, "assets/portraits/portraits.toml", '[portraits.cat]\ndefault = "absent"\n')
    with pytest.raises(BuildError, match="cat_absent.png") as caught:
        storyc.build(project, project / "generated")
    assert caught.value.path == project / "story/defs.toml"
    assert caught.value.line == 6


def test_sorted_files_global_labels_and_duplicate_locations(tmp_path):
    later = put(tmp_path, "story/z.story", "@later\nreturn\n")
    put(tmp_path, "story/a.story", "@start\ncall later\nend\n")
    storyc.build(tmp_path, tmp_path / "generated")
    assert code((tmp_path / "generated/story.cpp").read_text()) == [10, 3, 12, 11]
    put(tmp_path, "story/z.story", "# comment\n@start\n")
    with pytest.raises(BuildError, match="duplicata") as caught:
        storyc.build(tmp_path, tmp_path / "generated")
    assert caught.value.path == later and caught.value.line == 2


@pytest.mark.parametrize("with_directory", [False, True])
def test_empty_story_outputs(tmp_path, with_directory):
    if with_directory:
        (tmp_path / "story").mkdir()
    assert storyc.build(tmp_path, tmp_path / "generated") == []
    cpp = (tmp_path / "generated/story.cpp").read_text()
    header = (tmp_path / "generated/story.h").read_text()
    assert "kCodeSize = 0;" in cpp
    for name in ("String", "Label", "Speaker", "Item"):
        assert f"k{name}Count = 0;" in cpp
    for name in ("Flag", "Counter"):
        assert f"inline constexpr std::size_t k{name}Count = 0;" in header
    assert "const uint16_t kCode[] = {\n  0x0000," in cpp


def test_determinism_and_no_rewrite(project):
    header, cpp, dependencies = compile_story(project, FULL_SCRIPT)
    out = project / "generated"
    mtimes = [(out / name).stat().st_mtime_ns for name in ("story.h", "story.cpp")]
    assert storyc.build(project, out) == dependencies
    assert [(out / name).stat().st_mtime_ns for name in ("story.h", "story.cpp")] == mtimes
    other = project / "second-output"
    storyc.build(project, other)
    assert (other / "story.h").read_text() == header
    assert (other / "story.cpp").read_text() == cpp


def test_content_hash_contract(tmp_path):
    _, empty, _ = compile_story(tmp_path, "end")
    assert "kContentHash = 0x811C9DC5u;" in empty
    put(tmp_path, "story/defs.toml", '[flags]\nbool = ["ready", "owned"]\ncounter = ["errors"]\n')
    _, first, _ = compile_story(tmp_path, "end")
    value = 2166136261
    for byte in b"Fready\0Fowned\0Cerrors\0":
        value = ((value ^ byte) * 16777619) % (1 << 32)
    assert f"kContentHash = 0x{value:08X}u;" in first
    _, second, _ = compile_story(tmp_path, ": changed dialogue\nend")
    assert re.search(r"kContentHash = .*;", first)[0] == re.search(r"kContentHash = .*;", second)[0]
    put(tmp_path, "story/defs.toml", '[flags]\nbool = ["owned", "ready"]\ncounter = ["errors"]\n')
    _, reordered, _ = compile_story(tmp_path, "end")
    assert re.search(r"kContentHash = .*;", first)[0] != re.search(r"kContentHash = .*;", reordered)[0]


@pytest.mark.parametrize("full", [False, True])
def test_generated_cpp_compiles(project, tmp_path, full, syntax_check):
    root = project if full else tmp_path / "empty"
    if full:
        put(root, "story/main.story", FULL_SCRIPT)
    out = root / "generated"
    storyc.build(root, out)
    syntax_check(out / "story.cpp", "-pedantic-errors", "-Wall", "-Wextra")


def test_word_limits_and_leading_zeroes(tmp_path):
    _, cpp, _ = compile_story(tmp_path, "wait 0000065535\nmove CAT -32768 32767\nend")
    assert code(cpp) == [13, 65535, 17, 0, 32768, 32767, 12]
    assert_error(tmp_path, "wait " + "9" * 5000, 1, "numero fuori intervallo")
    _, cpp, _ = compile_story(tmp_path, "wait " + "0" * 5000 + "1")
    assert code(cpp) == [13, 1, 12]


@pytest.mark.parametrize(
    ("tail", "line"),
    [
        ("wait 1\nwait 1", 32768),
        (": dialogue", 32767),
        ('choice\n  "A" -> end\n  "B" -> end\n@end', 32767),
    ],
)
def test_bytecode_overflow_reports_the_instruction(tmp_path, tail, line):
    assert_error(tmp_path, "wait 0\n" * 32766 + tail, line, "bytecode troppo lungo")


def test_last_word_offset_is_valid(tmp_path):
    script = "wait 0\n" * 32765 + "goto finish\n@entry\ncheckpoint\ncheckpoint\n@finish"
    header, cpp, _ = compile_story(tmp_path, script)
    assert "kCodeSize = 65535;" in cpp
    assert code(cpp)[-5:] == [9, 65534, 27, 27, 12]
    assert "L_finish = 65534," in header


def test_implicit_end_cannot_overflow(tmp_path):
    assert_error(tmp_path, "wait 0\n" * 32767 + "checkpoint", 32768, "bytecode troppo lungo")


def test_file_end_does_not_fall_into_next_file(project):
    put(project, "story/a.story", "@a\nset ready\n")
    put(project, "story/b.story", "@b\nset owned\nend\n")
    out = project / "generated"
    storyc.build(project, out)
    cpp = (out / "story.cpp").read_text()
    assert code(cpp) == [3, 1, 12, 3, 0, 12]


def test_choice_is_terminal(tmp_path):
    assert_error(tmp_path, '@s\nchoice\n  "A" -> s\n  "B" -> s\nwait 1', 5, "irraggiungibile")


@pytest.mark.parametrize("count", [2, 4])
def test_choice_accepts_both_option_count_boundaries(tmp_path, count):
    _, cpp, _ = compile_story(tmp_path, "@start\nchoice\n" + '  "Again" -> start\n' * count)
    assert code(cpp) == [2, count] + [0, 0, 0, 65535] * count


def test_speaker_defaults_and_cpp_keywords_are_safe(tmp_path):
    put(tmp_path, "story/defs.toml", '[speakers.class]\n[flags]\nbool = ["return"]\ncounter = ["while"]\n')
    header, cpp, _ = compile_story(tmp_path, "@switch\nclass: hello\nend")
    assert "F_return = 0," in header
    assert "C_while = 0," in header
    assert "L_switch = 0," in header
    assert '{"class", 65535, 65535, 65535, 1, true, false, -1}' in cpp


def test_failed_validation_does_not_overwrite_outputs(tmp_path):
    header, cpp, _ = compile_story(tmp_path, "end")
    assert_error(tmp_path, "goto missing", 1, "etichetta sconosciuta")
    assert (tmp_path / "generated/story.h").read_text() == header
    assert (tmp_path / "generated/story.cpp").read_text() == cpp


def test_invalid_utf8_is_content_error(tmp_path):
    path = tmp_path / "story/main.story"
    path.parent.mkdir(parents=True)
    path.write_bytes(b": \xff")
    with pytest.raises(BuildError) as caught:
        storyc.build(tmp_path, tmp_path / "generated")
    assert caught.value.path == path and caught.value.line == 1
