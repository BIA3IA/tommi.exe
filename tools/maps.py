"""assets/maps/*.tmj (Tiled, JSON) → src/generated/maps.{h,cpp}

Ogni stanza è 15×10 tile da 32 px, con un solo tileset esterno (.tsj) in assets/tilesets/.
Livelli: "ground" (obbligatorio), "over" (sopra i personaggi, facoltativo), "objects".
visible_if / enabled_if: un flag, oppure "!flag" per "finché il flag è falso".
"""

from __future__ import annotations

import base64
import json
import re
import struct
import tomllib
from pathlib import Path

from common import GENERATED_HEADER, BuildError, c_bytes, c_identifier, c_string, write_if_changed

WIDTH, HEIGHT, TILE = 15, 10, 32
FLIP_FLAGS = 0xF0000000

# Proprietà ammesse per ogni classe di oggetto: (obbligatorie, facoltative)
KINDS = {
    "spawn": (set(), set()),
    "npc": ({"actor", "script"}, {"facing", "visible_if"}),
    "interact": ({"script"}, {"visible_if"}),
    "exit": ({"to_room", "to_spawn"}, {"enabled_if"}),
    "trigger": ({"script"}, {"once", "visible_if"}),
    "wall": (set(), {"visible_if"}),
}
MAX_OBJECTS = 64
FACINGS = {"down", "right", "up", "left"}


def properties(owner: dict) -> dict:
    return {p["name"]: p["value"] for p in owner.get("properties", [])}


def load_tileset(map_path: Path, ref: dict, root: Path) -> tuple[str, int, set[int]]:
    """Restituisce (nome dell'immagine, colonne, id dei tile solidi)."""
    if "source" not in ref:
        raise BuildError(map_path, None, "il tileset deve essere esterno (.tsj), non incorporato nella mappa")
    tsj = (map_path.parent / ref["source"]).resolve()
    if not tsj.is_file():
        raise BuildError(map_path, None, f"tileset inesistente: {ref['source']}")
    data = json.loads(tsj.read_text(encoding="utf-8"))
    if data.get("tilewidth") != TILE or data.get("tileheight") != TILE:
        raise BuildError(tsj, None, f"i tile devono essere {TILE}×{TILE}")
    image = (tsj.parent / data["image"]).resolve()
    tilesets_dir = (root / "assets" / "tilesets").resolve()
    if image.parent != tilesets_dir or not image.is_file():
        raise BuildError(tsj, None, f"l'immagine del tileset deve stare in assets/tilesets/: {data['image']}")
    solid = {t["id"] for t in data.get("tiles", []) if properties(t).get("solid") is True}
    return image.stem, data["columns"], solid


def layer_tiles(map_path: Path, layer: dict) -> list[int]:
    data = layer["data"]
    if isinstance(data, str):
        if layer.get("encoding") != "base64" or layer.get("compression"):
            raise BuildError(
                map_path, None, f"livello {layer['name']}: salva i livelli in CSV o base64 senza compressione"
            )
        raw = base64.b64decode(data)
        data = list(struct.unpack(f"<{len(raw) // 4}I", raw))
    if len(data) != WIDTH * HEIGHT:
        raise BuildError(map_path, None, f"livello {layer['name']}: {len(data)} tile invece di {WIDTH * HEIGHT}")
    return data


def story_names(root: Path) -> tuple[set[str] | None, set[str] | None]:
    """Etichette e flag della storia, per controllare i riferimenti. None se la storia non c'è ancora."""
    stories = sorted((root / "story").glob("*.story"))
    labels = None
    if stories:
        labels = set()
        for path in stories:
            labels |= set(
                re.findall(r"^\s*@([A-Za-z_][A-Za-z0-9_-]*)\s*$", path.read_text(encoding="utf-8"), re.MULTILINE)
            )
    flags = None
    defs = root / "story" / "defs.toml"
    if defs.is_file():
        flags = set(tomllib.loads(defs.read_text(encoding="utf-8")).get("flags", {}).get("bool", []))
    return labels, flags


def convert(path: Path, root: Path, labels: set[str] | None, flags: set[str] | None) -> dict:
    data = json.loads(path.read_text(encoding="utf-8"))
    if (data.get("width"), data.get("height")) != (WIDTH, HEIGHT) or data.get("infinite"):
        raise BuildError(path, None, f"la stanza deve essere {WIDTH}×{HEIGHT} tile, non infinita")
    if data.get("tilewidth") != TILE or data.get("tileheight") != TILE:
        raise BuildError(path, None, f"i tile devono essere {TILE}×{TILE}")
    if len(data.get("tilesets", [])) != 1:
        raise BuildError(path, None, "serve esattamente un tileset per stanza")

    tileset_ref = data["tilesets"][0]
    image, columns, solid_ids = load_tileset(path, tileset_ref, root)
    first_gid = tileset_ref["firstgid"]

    layers = {layer["name"]: layer for layer in data["layers"]}
    unknown = set(layers) - {"ground", "over", "objects"}
    if unknown:
        raise BuildError(
            path, None, f"livelli sconosciuti: {', '.join(sorted(unknown))} (ammessi: ground, over, objects)"
        )
    if "ground" not in layers:
        raise BuildError(path, None, "manca il livello ground")

    grids = {}
    for name in ("ground", "over"):
        if name not in layers:
            grids[name] = [0] * (WIDTH * HEIGHT)
            continue
        cells = []
        for i, gid in enumerate(layer_tiles(path, layers[name])):
            if gid & FLIP_FLAGS:
                raise BuildError(
                    path,
                    None,
                    f"livello {name}, cella ({i % WIDTH},{i // WIDTH}): i tile ruotati o specchiati non sono supportati",
                )
            local = gid - first_gid if gid else -1
            if local > 254:
                raise BuildError(path, None, "il tileset ha più di 255 tile")
            cells.append(local + 1)
        grids[name] = cells
    solid = [int(any(g[i] and (g[i] - 1) in solid_ids for g in grids.values())) for i in range(WIDTH * HEIGHT)]

    objects = []
    for obj in layers.get("objects", {}).get("objects", []):
        kind = obj.get("type", "")
        where = f"oggetto '{obj.get('name', '')}' (id {obj['id']})"
        if kind not in KINDS:
            raise BuildError(path, None, f"{where}: classe '{kind}' sconosciuta (ammesse: {', '.join(KINDS)})")
        props = properties(obj)
        required, optional = KINDS[kind]
        missing = required - set(props)
        extra = set(props) - required - optional
        if missing:
            raise BuildError(path, None, f"{where}: mancano le proprietà {', '.join(sorted(missing))}")
        if extra:
            raise BuildError(path, None, f"{where}: proprietà non previste {', '.join(sorted(extra))}")
        if kind == "spawn" and not obj.get("name"):
            raise BuildError(path, None, f"{where}: uno spawn deve avere un nome")
        if "facing" in props and props["facing"] not in FACINGS:
            raise BuildError(path, None, f"{where}: facing deve essere uno tra {', '.join(sorted(FACINGS))}")
        if labels is not None and "script" in props and props["script"] not in labels:
            raise BuildError(path, None, f"{where}: lo script @{props['script']} non esiste in story/")
        for key in ("visible_if", "enabled_if"):
            if flags is not None and key in props and props[key].removeprefix("!") not in flags:
                raise BuildError(path, None, f"{where}: il flag {props[key]} non è dichiarato in story/defs.toml")
        objects.append(
            {
                "kind": kind,
                "name": obj.get("name", ""),
                "rect": [round(obj["x"]), round(obj["y"]), round(obj.get("width", 0)), round(obj.get("height", 0))],
                **props,
            }
        )

    # RoomScene tiene un bit per oggetto per ricordare in quali trigger si trova Tommi.
    if len(objects) > MAX_OBJECTS:
        raise BuildError(path, None, f"{len(objects)} oggetti: al massimo {MAX_OBJECTS} per stanza")

    return {"name": path.stem, "image": image, "columns": columns, "grids": grids, "solid": solid, "objects": objects}


def check_links(rooms: list[dict], paths: dict[str, Path]) -> None:
    spawns = {r["name"]: {o["name"] for o in r["objects"] if o["kind"] == "spawn"} for r in rooms}
    for room in rooms:
        for obj in room["objects"]:
            if obj["kind"] != "exit":
                continue
            target, spawn = obj["to_room"], obj["to_spawn"]
            if target not in spawns:
                raise BuildError(paths[room["name"]], None, f"uscita verso una stanza inesistente: {target}")
            if spawn not in spawns[target]:
                raise BuildError(paths[room["name"]], None, f"uscita verso {target}: lo spawn '{spawn}' non esiste")


def opt(value: str | None) -> str:
    return c_string(value) if value else "nullptr"


def build(root: Path, out_dir: Path) -> list[Path]:
    paths = {p.stem: p for p in sorted((root / "assets" / "maps").glob("*.tmj"))}
    labels, flags = story_names(root)
    rooms = [convert(p, root, labels, flags) for p in paths.values()]
    check_links(rooms, paths)

    header = [
        GENERATED_HEADER,
        "#pragma once\n",
        "#include <cstddef>\n#include <cstdint>\n",
        '#include "images.h"\n',
        "namespace gen::map {\n",
        f"constexpr int kWidth = {WIDTH};",
        f"constexpr int kHeight = {HEIGHT};",
        f"constexpr int kTile = {TILE};\n",
        "enum class Kind : uint8_t { " + ", ".join(k.capitalize() for k in KINDS) + " };\n",
        "struct Object {",
        "  Kind kind;",
        "  const char* name;",
        "  int16_t x, y, w, h;",
        "  const char* actor;",
        "  const char* script;",
        "  const char* facing;",
        "  const char* condition;  // visible_if o enabled_if",
        "  const char* to_room;",
        "  const char* to_spawn;",
        "  bool once;",
        "};\n",
        "struct Room {",
        "  const char* name;",
        "  const img::Image* tileset;",
        "  uint8_t tileset_columns;",
        "  const uint8_t* ground;  // 0 vuoto, altrimenti indice del tile + 1",
        "  const uint8_t* over;",
        "  const uint8_t* solid;",
        "  const Object* objects;",
        "  uint8_t object_count;",
        "};\n",
        "extern const Room kRooms[];",
        "extern const size_t kRoomCount;",
        "const Room* find(const char* name);",
        "\n}  // namespace gen::map\n",
    ]

    source = [GENERATED_HEADER, '#include "maps.h"\n', "#include <cstring>\n", "namespace gen::map {\n"]
    for room in rooms:
        sym = c_identifier(room["name"])
        for layer in ("ground", "over"):
            source.append(
                f"static const uint8_t {sym}_{layer}[] = {{\n{c_bytes(bytes(room['grids'][layer]), WIDTH)}\n}};"
            )
        source.append(f"static const uint8_t {sym}_solid[] = {{\n{c_bytes(bytes(room['solid']), WIDTH)}\n}};")
        rows = []
        for o in room["objects"]:
            x, y, w, h = o["rect"]
            condition = o.get("visible_if") or o.get("enabled_if")
            rows.append(
                f"  {{Kind::{o['kind'].capitalize()}, {c_string(o['name'])}, {x}, {y}, {w}, {h}, "
                f"{opt(o.get('actor'))}, {opt(o.get('script'))}, {opt(o.get('facing'))}, {opt(condition)}, "
                f"{opt(o.get('to_room'))}, {opt(o.get('to_spawn'))}, {'true' if o.get('once') else 'false'}}},"
            )
        if not rows:
            rows.append('  {Kind::Wall, "", 0, 0, 0, 0, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, false},')
        source.append(f"static const Object {sym}_objects[] = {{\n" + "\n".join(rows) + "\n};\n")

    source.append("const Room kRooms[] = {")
    for room in rooms:
        sym = c_identifier(room["name"])
        image = c_identifier(f"tilesets_{room['image']}")
        source.append(
            f"  {{{c_string(room['name'])}, &img::{image}, {room['columns']}, {sym}_ground, {sym}_over, "
            f"{sym}_solid, {sym}_objects, {len(room['objects'])}}},"
        )
    source.append("  {nullptr, nullptr, 0, nullptr, nullptr, nullptr, nullptr, 0},  // evita un array vuoto")
    source += [
        "};",
        f"const size_t kRoomCount = {len(rooms)};\n",
        "const Room* find(const char* name) {",
        "  for (size_t i = 0; i < kRoomCount; ++i) {",
        "    if (std::strcmp(kRooms[i].name, name) == 0) return &kRooms[i];",
        "  }",
        "  return nullptr;",
        "}\n",
        "}  // namespace gen::map\n",
    ]

    write_if_changed(out_dir / "maps.h", "\n".join(header))
    write_if_changed(out_dir / "maps.cpp", "\n".join(source))
    return list(paths.values())
