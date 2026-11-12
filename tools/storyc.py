"""Compilatore .story → bytecode uint16_t e tabelle C++ (vedi docs/bytecode.md)."""

from __future__ import annotations

import re
import sys
import tomllib
from dataclasses import dataclass
from enum import IntEnum
from pathlib import Path
from typing import NoReturn

from common import GENERATED_HEADER, BuildError, c_identifier, c_string, c_u16, write_if_changed

NONE = 0xFFFF
NAME = r"[A-Za-z_][A-Za-z0-9_-]*"
COMPARISONS = {"==": 0, "!=": 1, "<": 2, "<=": 3, ">": 4, ">=": 5}
DIRECTIONS = {"up": 0, "down": 1, "left": 2, "right": 3}
MAX_CHOICES = 8  # come ScriptVM::kMaxChoices


class Op(IntEnum):
    DIALOGUE = 1
    CHOICE = 2
    SET = 3
    CLEAR = 4
    INC = 5
    RESET = 6
    IF_FLAG = 7
    IF_COUNTER = 8
    GOTO = 9
    CALL = 10
    RETURN = 11
    END = 12
    WAIT = 13
    FADE = 14
    ROOM = 15
    MOVE_TO = 16
    MOVE_BY = 17
    FACE = 18
    SHOW_ACTOR = 19
    HIDE_ACTOR = 20
    SHOW_IMAGE = 21
    HIDE_IMAGE = 22
    MUSIC = 23
    SFX = 24
    LED = 25
    GIVE = 26
    CHECKPOINT = 27
    SPECIAL = 28
    WALK_TO = 29


@dataclass(frozen=True)
class Source:
    path: Path
    line: int

    def fail(self, message: str) -> NoReturn:
        raise BuildError(self.path, self.line, message)


class Compiler:
    def __init__(self, root: Path):
        self.root = root
        self.sources: set[Path] = set()
        self.strings: list[str] = []
        self.string_ids: dict[str, int] = {}
        self.code: list[int] = []
        self.labels: dict[str, int] = {}
        self.label_identifiers: set[str] = set()
        self.fixups: list[tuple[int, str, Source]] = []
        self.flags: dict[str, int] = {}
        self.counters: dict[str, int] = {}
        self.speakers: dict[str, dict] = {}
        self.items: dict[str, dict] = {}
        self.toml_cache: dict[Path, tuple[dict, str]] = {}

    def read(self, path: Path) -> str:
        self.sources.add(path)
        try:
            return path.read_text(encoding="utf-8")
        except (OSError, UnicodeError) as error:
            raise BuildError(path, 1, str(error)) from error

    def toml(self, path: Path) -> dict:
        if path not in self.toml_cache:
            text = self.read(path)
            try:
                data = tomllib.loads(text)
            except tomllib.TOMLDecodeError as error:
                match = re.search(r"at line (\d+)", str(error))
                line = int(match[1]) if match else max(1, len(text.splitlines()))
                raise BuildError(path, line, str(error)) from error
            self.toml_cache[path] = (data, text)
        return self.toml_cache[path][0]

    def location(self, path: Path, section: str, key: str | None = None) -> Source:
        """Localizza le dichiarazioni TOML senza perdere l'ordine di tomllib."""
        text = self.toml_cache[path][1]
        current = ""
        section_line = 1
        found_section = not section
        for number, line in enumerate(text.splitlines(), 1):
            header = re.match(r"\s*\[([^\[\]]+)\]", line)
            if header:
                current = ".".join(part.strip().strip("\"'") for part in header[1].split("."))
                if current == section:
                    found_section = True
                    section_line = number
                    if key is None:
                        return Source(path, number)
            elif current == section and key is not None:
                assignment = re.match(r"\s*([\w-]+|\"[^\"]+\"|'[^']+')\s*=", line)
                if assignment and assignment[1].strip("\"'") == key:
                    return Source(path, number)
        if not found_section:
            parent, _, child = section.rpartition(".")
            return self.location(path, parent, child)
        return Source(path, section_line)

    def string(self, value: str, source: Source) -> int:
        if "\0" in value:
            source.fail("NUL non consentito nelle stringhe")
        if value not in self.string_ids:
            if len(self.strings) >= NONE:
                source.fail("troppe stringhe (massimo 65535)")
            self.string_ids[value] = len(self.strings)
            self.strings.append(value)
        return self.string_ids[value]

    def name(self, value: object, source: Source) -> str:
        if not isinstance(value, str) or not re.fullmatch(NAME, value):
            source.fail(f"nome non valido: {value!r}")
        return value

    def asset(self, relative: str, source: Source) -> None:
        path = self.root / "assets" / relative
        if not path.is_file():
            source.fail(f"risorsa inesistente: assets/{relative}")
        self.sources.add(path)

    def audio(self, kind: str, name: str, source: Source) -> None:
        path = self.root / "assets/audio/sfx.toml"
        if not path.is_file():
            source.fail(f"{kind} non dichiarato: {name} (assets/audio/sfx.toml mancante)")
        entries = self.toml(path).get(kind, {})
        if not isinstance(entries, dict) or name not in entries or not isinstance(entries[name], dict):
            source.fail(f"{kind} non dichiarato: {name}")

    def lookup(self, kind: str, name: str, source: Source) -> int:
        table = {"flag": self.flags, "counter": self.counters, "speaker": self.speakers, "item": self.items}[kind]
        if name not in table:
            source.fail(f"{kind} non dichiarato: {name}")
        return list(table).index(name)

    def enum_names(self, names: list | dict, source: Source) -> None:
        identifiers = set()
        for name in names:
            self.name(name, source)
            identifier = c_identifier(name)
            if identifier in identifiers:
                source.fail(f"nome duplicato o identificatore C++ ambiguo: {name}")
            identifiers.add(identifier)
        if len(identifiers) > NONE:
            source.fail("troppi identificatori (massimo 65535)")

    def default_expression(self, portrait: str) -> str:
        path = self.root / "assets/portraits/portraits.toml"
        if not path.is_file():
            return "neutral"
        data = self.toml(path)
        portraits = data.get("portraits", {})
        if not isinstance(portraits, dict):
            Source(path, 1).fail("portraits deve essere una tabella")
        config = portraits.get(portrait, {})
        loc = self.location(path, f"portraits.{portrait}", "default")
        if not isinstance(config, dict):
            loc.fail("il ritratto deve essere una tabella")
        return self.name(config.get("default", "neutral"), loc)

    def definitions(self):
        path = self.root / "story/defs.toml"
        if not path.is_file():
            return
        data = self.toml(path)
        for section in ("flags", "speakers", "items"):
            if not isinstance(data.get(section, {}), dict):
                self.location(path, "", section).fail(f"{section} deve essere una tabella")
        flags = data.get("flags", {})
        for key, table in (("bool", self.flags), ("counter", self.counters)):
            names = flags.get(key, [])
            loc = self.location(path, "flags", key)
            if not isinstance(names, list):
                loc.fail(f"flags.{key} deve essere una lista di nomi")
            self.enum_names(names, loc)
            table.update((name, index) for index, name in enumerate(names))
        for name in self.counters:
            if name in self.flags:
                self.location(path, "flags", "counter").fail(f"flag e counter omonimi: {name}")

        speakers = data.get("speakers", {})
        self.enum_names(speakers, self.location(path, "speakers"))
        for name, settings in speakers.items():
            section = f"speakers.{name}"
            loc = self.location(path, section)
            if not isinstance(settings, dict):
                loc.fail("speaker deve essere una tabella")
            speaker = {
                "name": name,
                "portrait": NONE,
                "voice": NONE,
                "default_expression": NONE,
                "speed": 1,
                "asterisk": True,
                "show_name": False,
                "led": -1,
            }
            for key in ("asterisk", "show_name"):
                value = settings.get(key, speaker[key])
                if type(value) is not bool:
                    self.location(path, section, key).fail(f"{key} deve essere booleano")
                speaker[key] = value
            speed = settings.get("speed", 1)
            if type(speed) is not int or not 1 <= speed <= 65535:
                self.location(path, section, "speed").fail("speed deve essere tra 1 e 65535")
            speaker["speed"] = speed
            if "led" in settings:
                led = settings["led"]
                if not isinstance(led, str) or not re.fullmatch(r"#[0-9a-fA-F]{6}", led):
                    self.location(path, section, "led").fail("led deve essere #rrggbb")
                speaker["led"] = int(led[1:], 16)
            if "portrait" in settings:
                loc = self.location(path, section, "portrait")
                portrait = self.name(settings["portrait"], loc)
                expression = self.default_expression(portrait)
                self.asset(f"portraits/{portrait}_{expression}.png", loc)
                speaker["portrait"] = self.string(portrait, loc)
                speaker["default_expression"] = self.string(expression, loc)
            if "voice" in settings:
                loc = self.location(path, section, "voice")
                voice = self.name(settings["voice"], loc)
                self.audio("voices", voice, loc)
                speaker["voice"] = self.string(voice, loc)
            self.speakers[name] = speaker

        items = data.get("items", {})
        self.enum_names(items, self.location(path, "items"))
        for name, settings in items.items():
            loc = self.location(path, "items", name)
            if not isinstance(settings, dict):
                loc.fail("item deve essere una tabella con image e name")
            image = self.name(settings.get("image"), loc)
            display_name = settings.get("name")
            if not isinstance(display_name, str) or not display_name:
                loc.fail("item.name deve essere una stringa non vuota")
            self.asset(f"images/{image}.png", loc)
            flag = self.lookup("flag", name, loc)
            self.items[name] = {
                "name": name,
                "image": self.string(image, loc),
                "display_name": self.string(display_name, loc),
                "flag": flag,
            }

    def text(self, text: str, source: Source, warn: bool = True) -> int:
        shaking = False
        visible = []
        for token in re.split(r"(\{[^{}]*\})", text):
            if token.startswith("{") and token.endswith("}"):
                if token == "{CAT_NAME}":
                    visible.append("M" * 10)
                elif token == "{shake}":
                    if shaking:
                        source.fail("shake annidato non consentito")
                    shaking = True
                elif token == "{/shake}":
                    if not shaking:
                        source.fail("shake non bilanciato")
                    shaking = False
                elif not re.fullmatch(r"\{(?:p:[0-9]+|s:[0-9]+)\}", token):
                    source.fail(f"comando inline sconosciuto: {token}")
                else:
                    number = self.integer(token[3:-1], source)
                    if token[1] == "s" and number == 0:
                        source.fail(f"valore inline fuori intervallo: {token}")
            else:
                if "{" in token or "}" in token:
                    source.fail("comando inline malformato")
                visible.append(token)
        if shaking:
            source.fail("shake non bilanciato")
        if warn and len("".join(visible)) > 3 * 34:
            print(
                f"{source.path}:{source.line}: warning: battuta oltre 3 righe × 34 caratteri nel caso peggiore",
                file=sys.stderr,
            )
        return self.string(text, source)

    def emit(self, op: Op, *operands: int):
        self.code.extend((int(op), *operands))

    def check_code_size(self, source: Source):
        if len(self.code) > NONE:
            source.fail("bytecode troppo lungo (massimo 65535 parole)")

    def target(self, label: str, source: Source):
        self.fixups.append((len(self.code), label, source))
        self.code.append(0)

    def integer(self, value: str, source: Source, signed: bool = False, maximum: int = 65535) -> int:
        # Limita anche le cifre prima di int(), per errori di contenuto sempre diagnostici.
        digits = value.lstrip("+-").lstrip("0") or "0"
        if len(digits) > 5:
            source.fail(f"numero fuori intervallo: {value}")
        number = int(digits) * (-1 if value.startswith("-") else 1)
        if not (-32768 if signed else 0) <= number <= (32767 if signed else maximum):
            source.fail(f"numero fuori intervallo: {value}")
        return number & 0xFFFF

    def choice(self, lines: list[str], index: int, source: Source) -> int:
        indent = len(lines[index]) - len(lines[index].lstrip())
        options = []
        index += 1
        option_indent = None
        while index < len(lines):
            raw = lines[index]
            text = raw.strip()
            if not text or text.startswith("#"):
                index += 1
                continue
            width = len(raw) - len(raw.lstrip())
            if width <= indent:
                break
            loc = Source(source.path, index + 1)
            if option_indent is None:
                option_indent = width
            if width != option_indent:
                loc.fail("rientro incoerente nelle opzioni choice")
            match = re.fullmatch(
                r'"((?:[^"\\]|\\["\\])*)"\s*->\s*(' + NAME + r")(?:\s+\[if\s+(not\s+)?(" + NAME + r")\])?", text
            )
            if not match:
                loc.fail("opzione choice malformata")
            label_text = re.sub(r'\\(["\\])', r"\1", match[1])
            text_id = self.text(label_text, loc, warn=False)
            condition = 0
            flag = NONE
            if match[4]:
                condition = 2 if match[3] else 1
                flag = self.lookup("flag", match[4], loc)
            options.append((text_id, match[2], condition, flag, loc))
            if len(options) > MAX_CHOICES:
                source.fail(f"choice richiede da 2 a {MAX_CHOICES} opzioni")
            index += 1
        if len(options) < 2:
            source.fail(f"choice richiede da 2 a {MAX_CHOICES} opzioni")
        self.emit(Op.CHOICE, len(options))
        for text_id, target, condition, flag, loc in options:
            self.code.append(text_id)
            self.target(target, loc)
            self.code.extend((condition, flag))
        self.check_code_size(source)
        return index

    def script(self, path: Path):
        lines = self.read(path).splitlines()
        index = 0
        unreachable = False
        while index < len(lines):
            source = Source(path, index + 1)
            text = lines[index].strip()
            index += 1
            if not text or text.startswith("#"):
                continue
            match = re.fullmatch("@(" + NAME + ")", text)
            if match:
                name = match[1]
                if name in self.labels:
                    source.fail(f"etichetta duplicata: {name}")
                identifier = c_identifier(name)
                if identifier in self.label_identifiers:
                    source.fail(f"identificatore C++ ambiguo per etichetta: {name}")
                self.label_identifiers.add(identifier)
                self.labels[name] = len(self.code)
                unreachable = False
                continue
            if unreachable:
                source.fail("istruzione irraggiungibile dopo goto/end/return; aggiungere un'etichetta")
            dialogue = re.fullmatch(r"(?:(" + NAME + r")(?:\[(" + NAME + r")\])?)?:\s?(.*)", text)
            if dialogue:
                speaker_name, expression, body = dialogue.groups()
                speaker_id = NONE
                expression_id = NONE
                if speaker_name:
                    speaker_id = self.lookup("speaker", speaker_name, source)
                    speaker = self.speakers[speaker_name]
                    expression_id = speaker["default_expression"]
                    if expression:
                        if speaker["portrait"] == NONE:
                            source.fail(f"espressione per speaker senza portrait: {speaker_name}")
                        portrait = self.strings[speaker["portrait"]]
                        self.asset(f"portraits/{portrait}_{expression}.png", source)
                        expression_id = self.string(expression, source)
                self.emit(Op.DIALOGUE, speaker_id, expression_id, self.text(body, source))
                self.check_code_size(source)
                continue
            if text == "choice":
                index = self.choice(lines, index - 1, source)
                unreachable = True
                continue
            if match := re.fullmatch(r"(set|clear|inc|reset)\s+(" + NAME + ")", text):
                command, name = match.groups()
                kind = "flag" if command in ("set", "clear") else "counter"
                self.emit(Op[command.upper()], self.lookup(kind, name, source))
            elif match := re.fullmatch(r"if\s+(not\s+)?(" + NAME + r")\s*->\s*(" + NAME + ")", text):
                self.emit(Op.IF_FLAG, self.lookup("flag", match[2], source), 0 if match[1] else 1)
                self.target(match[3], source)
            elif match := re.fullmatch(
                r"if\s+(" + NAME + r")\s*(==|!=|<=|>=|<|>)\s*([0-9]+)\s*->\s*(" + NAME + ")", text
            ):
                self.emit(
                    Op.IF_COUNTER,
                    self.lookup("counter", match[1], source),
                    COMPARISONS[match[2]],
                    self.integer(match[3], source, maximum=255),
                )
                self.target(match[4], source)
            elif match := re.fullmatch(r"(goto|call)\s+(" + NAME + ")", text):
                self.emit(Op[match[1].upper()])
                self.target(match[2], source)
                unreachable = match[1] == "goto"
            elif text in ("return", "end", "checkpoint", "hide image"):
                self.emit(
                    {"return": Op.RETURN, "end": Op.END, "checkpoint": Op.CHECKPOINT, "hide image": Op.HIDE_IMAGE}[text]
                )
                unreachable = text in ("return", "end")
            elif match := re.fullmatch(r"wait\s+([0-9]+)", text):
                self.emit(Op.WAIT, self.integer(match[1], source))
            elif match := re.fullmatch(r"fade\s+(out|in)", text):
                self.emit(Op.FADE, int(match[1] == "in"))
            elif match := re.fullmatch(r"room\s+(" + NAME + r")\s+(" + NAME + ")", text):
                self.asset(f"maps/{match[1]}.tmj", source)
                self.emit(Op.ROOM, self.string(match[1], source), self.string(match[2], source))
            elif match := re.fullmatch(r"move\s+(" + NAME + r")\s+to\s+(" + NAME + ")", text):
                self.emit(Op.MOVE_TO, self.string(match[1], source), self.string(match[2], source))
            elif match := re.fullmatch(r"walk\s+(" + NAME + r")\s+to\s+(" + NAME + ")", text):
                self.emit(Op.WALK_TO, self.string(match[1], source), self.string(match[2], source))
            elif match := re.fullmatch(r"move\s+(" + NAME + r")\s+([+-]?[0-9]+)\s+([+-]?[0-9]+)", text):
                self.emit(
                    Op.MOVE_BY,
                    self.string(match[1], source),
                    self.integer(match[2], source, signed=True),
                    self.integer(match[3], source, signed=True),
                )
            elif match := re.fullmatch(r"face\s+(" + NAME + r")\s+(up|down|left|right)", text):
                self.emit(Op.FACE, self.string(match[1], source), DIRECTIONS[match[2]])
            elif match := re.fullmatch(r"(show|hide)\s+actor\s+(" + NAME + ")", text):
                self.emit(Op.SHOW_ACTOR if match[1] == "show" else Op.HIDE_ACTOR, self.string(match[2], source))
            elif match := re.fullmatch(r"show\s+image\s+(" + NAME + r")\s+([+-]?[0-9]+)\s+([+-]?[0-9]+)", text):
                self.asset(f"images/{match[1]}.png", source)
                self.emit(
                    Op.SHOW_IMAGE,
                    self.string(match[1], source),
                    self.integer(match[2], source, signed=True),
                    self.integer(match[3], source, signed=True),
                )
            elif match := re.fullmatch(r"(music|sfx)\s+(" + NAME + ")", text):
                command, name = match.groups()
                if command == "music" and name == "stop":
                    self.emit(Op.MUSIC, NONE)
                else:
                    if command == "music":
                        self.asset(f"audio/music/{name}.mus", source)
                    else:
                        self.audio("sfx", name, source)
                    self.emit(Op.MUSIC if command == "music" else Op.SFX, self.string(name, source))
            elif match := re.fullmatch(r"led\s+(#[0-9a-fA-F]{6}|off)", text):
                color = 0 if match[1] == "off" else int(match[1][1:], 16)
                self.emit(Op.LED, color >> 16, (color >> 8) & 255, color & 255)
            elif match := re.fullmatch(r"give\s+(" + NAME + ")", text):
                self.emit(Op.GIVE, self.lookup("item", match[1], source))
            elif match := re.fullmatch(r"special\s+(" + NAME + ")", text):
                self.emit(Op.SPECIAL, self.string(match[1], source))
            else:
                source.fail(f"istruzione malformata: {text}")
            self.check_code_size(source)
        # Senza questo, la fine di un file proseguirebbe nella prima scena del file dopo.
        if not unreachable:
            self.emit(Op.END)
            self.check_code_size(Source(path, max(1, len(lines))))

    def compile(self):
        self.definitions()
        for path in sorted((self.root / "story").glob("*.story")):
            if path.is_file():
                self.script(path)
        for offset, name, source in self.fixups:
            if name not in self.labels:
                source.fail(f"etichetta sconosciuta: {name}")
            self.code[offset] = self.labels[name]

    def content_hash(self) -> int:
        value = 2166136261
        for kind, names in ((b"F", self.flags), (b"C", self.counters)):
            for name in names:
                for byte in kind + name.encode("utf-8") + b"\0":
                    value = ((value ^ byte) * 16777619) & 0xFFFFFFFF
        return value

    def header(self) -> str:
        enums = []
        for name, prefix, entries in (
            ("Flag", "F_", self.flags),
            ("Counter", "C_", self.counters),
            ("Label", "L_", self.labels),
        ):
            body = "\n".join(f"  {prefix}{c_identifier(key)} = {value}," for key, value in entries.items())
            enums.append(f"enum class {name} : uint16_t {{\n{body}\n}};")
        opcodes = "\n".join(f"  {op.name} = {int(op)}," for op in Op)
        return (
            GENERATED_HEADER
            + """#pragma once
#include <cstdint>
#include <cstddef>

namespace gen::story {
inline constexpr uint16_t kNone = 0xFFFF;
inline constexpr uint16_t kBytecodeVersion = 1;
enum class Op : uint16_t {
"""
            + opcodes
            + "\n};\n"
            + "\n".join(enums)
            + """
struct LabelEntry { const char* name; uint16_t offset; };
struct StateName { const char* name; uint16_t id; };
struct Speaker {
  const char* name;
  uint16_t portrait, voice, default_expression, speed;
  bool asterisk, show_name;
  int32_t led;
};
struct Item { const char* name; uint16_t image, display_name, flag; };

extern const uint16_t kCode[];
extern const std::size_t kCodeSize;
extern const char* const kStrings[];
extern const std::size_t kStringCount;
extern const LabelEntry kLabels[];
extern const std::size_t kLabelCount;
extern const StateName kFlagNames[];
inline constexpr std::size_t kFlagCount = """
            + str(len(self.flags))
            + """;
extern const StateName kCounterNames[];
inline constexpr std::size_t kCounterCount = """
            + str(len(self.counters))
            + """;
extern const Speaker kSpeakers[];
extern const std::size_t kSpeakerCount;
extern const Item kItems[];
extern const std::size_t kItemCount;
extern const uint32_t kContentHash;
}  // namespace gen::story
"""
        )

    def cpp(self) -> str:
        chunks = [
            GENERATED_HEADER,
            '#include "story.h"\n\nnamespace gen::story {\n',
            "const uint16_t kCode[] = {\n",
            c_u16(self.code or [0]),
            f"\n}};\nconst std::size_t kCodeSize = {len(self.code)};\n",
        ]

        def table(type_name: str, name: str, count: str | None, rows: list[str], sentinel: str):
            chunks.append(f"const {type_name} {name}[] = {{\n")
            chunks.extend(f"  {row},\n" for row in (rows or [sentinel]))
            chunks.append("};\n" + (f"const std::size_t {count} = {len(rows)};\n" if count else ""))

        table("char* const", "kStrings", "kStringCount", [c_string(s) for s in self.strings], "nullptr")
        table(
            "LabelEntry",
            "kLabels",
            "kLabelCount",
            [f"{{{c_string(n)}, {v}}}" for n, v in self.labels.items()],
            "{nullptr, 0}",
        )
        for name, values in (("Flag", self.flags), ("Counter", self.counters)):
            # I conteggi di flag e contatori sono constexpr nell'header: servono a dimensionare GameState.
            table(
                "StateName",
                f"k{name}Names",
                None,
                [f"{{{c_string(n)}, {v}}}" for n, v in values.items()],
                "{nullptr, 0}",
            )
        speakers = []
        for speaker in self.speakers.values():
            fields = [c_string(speaker["name"])]
            fields.extend(str(speaker[key]) for key in ("portrait", "voice", "default_expression", "speed"))
            fields.extend(str(speaker[key]).lower() for key in ("asterisk", "show_name"))
            fields.append(str(speaker["led"]))
            speakers.append("{" + ", ".join(fields) + "}")
        table("Speaker", "kSpeakers", "kSpeakerCount", speakers, "{nullptr, kNone, kNone, kNone, 1, true, false, -1}")
        items = [
            "{"
            + c_string(item["name"])
            + ", "
            + ", ".join(str(item[key]) for key in ("image", "display_name", "flag"))
            + "}"
            for item in self.items.values()
        ]
        table("Item", "kItems", "kItemCount", items, "{nullptr, kNone, kNone, kNone}")
        chunks.append(f"const uint32_t kContentHash = 0x{self.content_hash():08X}u;\n}}  // namespace gen::story\n")
        return "".join(chunks)


def build(root: Path, out_dir: Path) -> list[Path]:
    compiler = Compiler(root)
    compiler.compile()
    write_if_changed(out_dir / "story.h", compiler.header())
    write_if_changed(out_dir / "story.cpp", compiler.cpp())
    return sorted(compiler.sources)
