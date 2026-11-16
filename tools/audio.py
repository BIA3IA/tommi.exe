"""assets/audio/sfx.toml e assets/audio/music/*.mus → src/generated/audio.{h,cpp}"""

from __future__ import annotations

import re
import tomllib
from pathlib import Path
from typing import NoReturn

from common import GENERATED_HEADER, BuildError, c_string, write_if_changed

TONE_DEFAULTS = {
    "frequency": 440,
    "end_frequency": 440,
    "duration": 40,
    "attack": 2,
    "release": 15,
    "volume": 40,
    "duty": 50,
}
RANGES = {
    "frequency": (20, 5000),
    "end_frequency": (20, 5000),
    "duration": (1, 5000),
    "attack": (0, 5000),
    "release": (0, 5000),
    "volume": (0, 127),
    "variation": (0, 1000),
    "every": (1, 16),
}
WAVES = {"pulse": "Pulse", "triangle": "Triangle", "noise": "Noise"}
NAME = r"[A-Za-z_][A-Za-z0-9_]*"

Track = tuple[Path, str, int, list[list[int]]]
Entries = dict[str, list[tuple[str, dict]]]


def parse_music(path: Path) -> Track:
    if not re.fullmatch(NAME, path.stem):
        raise BuildError(path, 1, f"nome non valido: {path.stem}")
    try:
        text = path.read_text(encoding="utf-8")
        raw = tomllib.loads(text)
    except (OSError, UnicodeError, tomllib.TOMLDecodeError) as err:
        raise BuildError(path, 1, str(err)) from err

    def fail(key: str, message: str) -> NoReturn:
        pattern = r"\s*" + re.escape(key) + r"\s*="
        line = next((i for i, content in enumerate(text.splitlines(), 1) if re.match(pattern, content)), 1)
        raise BuildError(path, line, message)

    for key in raw:
        if key not in ("volume", "notes"):
            fail(key, f"chiave sconosciuta: {key}")
    volume = raw.get("volume", 12)
    if type(volume) is not int or not 0 <= volume <= 127:
        fail("volume", "volume: usare un intero tra 0 e 127")
    notes = raw.get("notes")
    if not isinstance(notes, list) or not 1 <= len(notes) <= 256:
        fail("notes", "notes: servono da 1 a 256 coppie [frequenza, durata_ms]")
    for note in notes:
        if not isinstance(note, list) or len(note) != 2 or any(type(value) is not int for value in note):
            fail("notes", "ogni nota richiede [frequenza, durata_ms] intere")
        frequency, duration = note
        if frequency != 0 and not 20 <= frequency <= 5000:
            fail("notes", "frequenza: 0 per una pausa, oppure da 20 a 5000 Hz")
        if not 1 <= duration <= 5000:
            fail("notes", "durata: usare da 1 a 5000 ms")
    return path, path.stem, volume, notes


def music_sources(root: Path) -> list[Track]:
    return [parse_music(path) for path in sorted((root / "assets/audio/music").glob("*.mus"))]


def parse_sfx(path: Path) -> Entries:
    try:
        text = path.read_text(encoding="utf-8") if path.exists() else ""
    except (OSError, UnicodeError) as err:
        raise BuildError(path, 1, str(err)) from err
    section = ""
    locations = {}
    for line, content in enumerate(text.splitlines(), 1):
        if match := re.match(r"\s*\[([^\]]+)\]", content):
            section = ".".join(part.strip().strip("\"'") for part in match[1].split("."))
            locations[(section, None)] = line
        elif match := re.match(r"\s*([\w-]+|\"[^\"]+\"|'[^']+')\s*=", content):
            locations[(section, match[1].strip("\"'"))] = line

    def fail(section: str, key: str | None, message: str) -> NoReturn:
        line = locations.get((section, key), locations.get((section, None), locations.get(("", section), 1)))
        raise BuildError(path, line, message)

    try:
        data = tomllib.loads(text)
    except tomllib.TOMLDecodeError as err:
        line = getattr(err, "lineno", None)
        if line is None:
            match = re.search(r"at line (\d+)", str(err))
            line = int(match[1]) if match else len(text.splitlines()) or 1
        raise BuildError(path, line, f"TOML non valido: {err}") from err

    for key in data:
        if key not in ("voices", "sfx"):
            fail(key, None, f"chiave sconosciuta: {key}")

    entries: Entries = {"voices": [], "sfx": []}
    for kind, parsed in entries.items():
        group = data.get(kind, {})
        if not isinstance(group, dict):
            fail("", kind, f"{kind}: serve una tabella")
        for name, raw in sorted(group.items()):
            section = f"{kind}.{name}"
            if not re.fullmatch(NAME, name):
                fail(section, None, f"nome non valido: {name}")
            if not isinstance(raw, dict):
                fail(kind, name, f"{name}: serve una tabella")
            allowed = set(TONE_DEFAULTS) | {"waveform"}
            if kind == "voices":
                allowed |= {"variation", "every"}
            for key in raw:
                if key not in allowed:
                    fail(section, key, f"chiave sconosciuta: {key}")
            values = TONE_DEFAULTS | {"waveform": "pulse"}
            if kind == "voices":
                values |= {"variation": 20, "every": 1}
            values.update(raw)
            if "end_frequency" not in raw:
                values["end_frequency"] = values["frequency"]
            for key, value in values.items():
                if key == "waveform":
                    if not isinstance(value, str) or value not in WAVES:
                        fail(section, key, "waveform: usare pulse, triangle o noise")
                    if kind == "voices" and value not in ("pulse", "triangle"):
                        fail(section, key, "le voci usano pulse o triangle sul canale dedicato")
                elif key == "duty":
                    if type(value) is not int or value not in (12, 25, 50):
                        fail(section, key, "duty: usare 12 (12,5%), 25 o 50")
                else:
                    low, high = RANGES[key]
                    if kind == "voices" and key == "duration":
                        low, high = 20, 60
                    if type(value) is not int or not low <= value <= high:
                        fail(section, key, f"{key}: intero tra {low} e {high}")
            for key in ("attack", "release"):
                if values[key] > values["duration"]:
                    fail(section, key, f"{key} supera duration")
            if kind == "voices":
                if values["end_frequency"] != values["frequency"]:
                    fail(section, "end_frequency", "le voci non usano sweep")
                if values["frequency"] - values["variation"] < 20 or values["frequency"] + values["variation"] > 5000:
                    fail(section, "variation", "variation esce dall'intervallo delle frequenze")
            parsed.append((name, values))
    return entries


def generate(entries: Entries, tracks: list[Track]) -> tuple[str, str]:
    header = [
        GENERATED_HEADER,
        "#pragma once",
        '#include "../engine/synth.h"',
        "#include <cstddef>",
        "",
        "namespace gen::audio {",
        "",
        "using engine::Voice;",
        "using engine::Sfx;",
        "",
        "struct NamedVoice { const char* name; const Voice* voice; };",
        "struct NamedSfx { const char* name; const Sfx* sfx; };",
        "",
    ]
    source = [GENERATED_HEADER, '#include "audio.h"', "#include <cstring>", "", "namespace gen::audio {", ""]
    for kind, ctype, prefix in (("voices", "Voice", "voice"), ("sfx", "Sfx", "sfx")):
        for name, values in entries[kind]:
            symbol = f"{prefix}_{name}"
            header.append(f"extern const {ctype} {symbol};")
            tone = "{" + ", ".join(str(values[key]) for key in TONE_DEFAULTS) + "}"
            if kind == "voices":
                initializer = (
                    f"{{{tone}, {values['variation']}, {values['every']}, "
                    f"engine::Waveform::{WAVES[values['waveform']]}}}"
                )
            else:
                initializer = f"{{engine::Waveform::{WAVES[values['waveform']]}, {tone}}}"
            source.append(f"const {ctype} {symbol} = {initializer};")
        table = "kVoices" if kind == "voices" else "kSfx"
        count = "kVoiceCount" if kind == "voices" else "kSfxCount"
        function = f"find_{prefix}"
        header += [
            f"extern const Named{ctype} {table}[];",
            f"extern const size_t {count};",
            f"const {ctype}* {function}(const char* name);",
            "",
        ]
        source.append(f"const Named{ctype} {table}[] = {{")
        for name, _ in entries[kind]:
            source.append(f"  {{{c_string(name)}, &{prefix}_{name}}},")
        source += [
            "  {nullptr, nullptr},",
            "};",
            f"const size_t {count} = {len(entries[kind])};",
            "",
            f"const {ctype}* {function}(const char* name) {{",
            "  if (!name) return nullptr;",
            f"  for (size_t i = 0; i < {count}; ++i) {{",
            f"    if (std::strcmp({table}[i].name, name) == 0) return {table}[i].{prefix};",
            "  }",
            "  return nullptr;",
            "}",
            "",
        ]
    header += [
        "struct NamedMusic { const char* name; const engine::Music* music; };",
        "extern const NamedMusic kMusic[];",
        "extern const size_t kMusicCount;",
        "const engine::Music* find_music(const char* name);",
        "",
    ]
    for _, name, volume, notes in tracks:
        header.append(f"extern const engine::Music music_{name};")
        source.append(f"static const engine::MusicNote notes_{name}[] = {{")
        source.extend(f"  {{{frequency}, {duration}}}," for frequency, duration in notes)
        source += ["};", f"const engine::Music music_{name} = {{notes_{name}, {len(notes)}, {volume}}};"]
    source.append("const NamedMusic kMusic[] = {")
    source.extend(f"  {{{c_string(name)}, &music_{name}}}," for _, name, _, _ in tracks)
    source += [
        "  {nullptr, nullptr},",
        "};",
        f"const size_t kMusicCount = {len(tracks)};",
        "const engine::Music* find_music(const char* name) {",
        "  if (!name) return nullptr;",
        "  for (size_t i = 0; i < kMusicCount; ++i) {",
        "    if (std::strcmp(kMusic[i].name, name) == 0) return kMusic[i].music;",
        "  }",
        "  return nullptr;",
        "}",
        "",
    ]
    header.append("}  // namespace gen::audio\n")
    source.append("}  // namespace gen::audio\n")
    return "\n".join(header), "\n".join(source)


def build(root: Path, out_dir: Path) -> list[Path]:
    path = root / "assets/audio/sfx.toml"
    entries = parse_sfx(path)
    tracks = music_sources(root)
    header, source = generate(entries, tracks)
    write_if_changed(out_dir / "audio.h", header)
    write_if_changed(out_dir / "audio.cpp", source)
    return ([path] if path.exists() else []) + [track[0] for track in tracks]
