import json

import pytest
from PIL import Image

import maps
from common import BuildError

W, H = maps.WIDTH, maps.HEIGHT


@pytest.fixture
def project(tmp_path):
    tilesets = tmp_path / "assets/tilesets"
    tilesets.mkdir(parents=True)
    Image.new("RGBA", (64, 32), (255, 255, 255, 255)).save(tilesets / "t.png")
    tsj = {
        "image": "t.png",
        "tilewidth": 32,
        "tileheight": 32,
        "columns": 2,
        "tiles": [{"id": 1, "properties": [{"name": "solid", "type": "bool", "value": True}]}],
    }
    (tilesets / "t.tsj").write_text(json.dumps(tsj))
    (tmp_path / "assets/maps").mkdir()
    return tmp_path


def write_room(root, name, ground=None, objects=(), **extra):
    data = {
        "width": W,
        "height": H,
        "tilewidth": 32,
        "tileheight": 32,
        "infinite": False,
        "tilesets": [{"firstgid": 1, "source": "../tilesets/t.tsj"}],
        "layers": [
            {"name": "ground", "type": "tilelayer", "data": ground or [1] * (W * H)},
            {
                "name": "objects",
                "type": "objectgroup",
                "objects": [
                    {"id": i, "x": 0, "y": 0, "width": 32, "height": 32, **o} for i, o in enumerate(objects, 1)
                ],
            },
        ],
    }
    data.update(extra)
    (root / f"assets/maps/{name}.tmj").write_text(json.dumps(data))


def prop(**kw):
    return [{"name": k, "type": "string", "value": v} for k, v in kw.items()]


def test_solid_cells_come_from_tile_properties(project):
    ground = [1] * (W * H)
    ground[3] = 2
    write_room(project, "A", ground, [{"type": "spawn", "name": "s"}])
    maps.build(project, project / "out")
    cpp = (project / "out/maps.cpp").read_text()
    solid = cpp.split("A_solid[] = {", 1)[1].split("};", 1)[0]
    assert solid.split()[0] == "0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,"


def test_exits_must_lead_to_existing_room_and_spawn(project):
    write_room(project, "A", objects=[{"type": "exit", "properties": prop(to_room="B", to_spawn="x")}])
    with pytest.raises(BuildError, match="stanza inesistente: B"):
        maps.build(project, project / "out")
    write_room(project, "B", objects=[{"type": "spawn", "name": "y"}])
    with pytest.raises(BuildError, match="spawn 'x' non esiste"):
        maps.build(project, project / "out")


@pytest.mark.parametrize(
    ("obj", "message"),
    [
        ({"type": "door"}, "classe 'door' sconosciuta"),
        ({"type": "npc", "properties": prop(actor="bia")}, "mancano le proprietà script"),
        ({"type": "interact", "properties": prop(script="x", colour="red")}, "non previste colour"),
        ({"type": "npc", "properties": prop(actor="bia", script="x", facing="north")}, "facing deve essere"),
        ({"type": "spawn", "name": ""}, "deve avere un nome"),
    ],
)
def test_object_errors(project, obj, message):
    write_room(project, "A", objects=[obj])
    with pytest.raises(BuildError, match=message):
        maps.build(project, project / "out")


def test_too_many_objects_are_rejected(project):
    write_room(project, "A", objects=[{"type": "spawn", "name": f"s{i}"} for i in range(maps.MAX_OBJECTS + 1)])
    with pytest.raises(BuildError, match="al massimo 64"):
        maps.build(project, project / "out")


def test_wrong_size_and_flipped_tiles_are_rejected(project):
    write_room(project, "A", width=20)
    with pytest.raises(BuildError, match="15×10"):
        maps.build(project, project / "out")
    ground = [1] * (W * H)
    ground[5] = 1 | 0x80000000
    write_room(project, "A", ground)
    with pytest.raises(BuildError, match=r"cella \(5,0\).*specchiati"):
        maps.build(project, project / "out")


def test_scripts_are_checked_once_the_story_exists(project):
    write_room(project, "A", objects=[{"type": "interact", "properties": prop(script="mirror")}])
    maps.build(project, project / "out")
    (project / "story").mkdir()
    (project / "story/hub.story").write_text("@other\nend\n")
    with pytest.raises(BuildError, match="@mirror non esiste"):
        maps.build(project, project / "out")
    (project / "story/hub.story").write_text("@mirror\nend\n")
    maps.build(project, project / "out")


def test_generated_cpp_compiles(project, syntax_check):
    write_room(
        project,
        "A",
        objects=[
            {"type": "spawn", "name": "s"},
            {"type": "npc", "name": "bia", "properties": prop(actor="bia", script="talk", facing="down")},
        ],
    )
    out = project / "out"
    maps.build(project, out)
    (out / "images.h").write_text(
        "#pragma once\nnamespace gen::img { struct Image {}; extern const Image tilesets_t; }\n"
    )
    syntax_check(out / "maps.cpp", "-I", str(out))


def test_negated_condition_is_checked_without_the_bang(project):
    (project / "story").mkdir()
    (project / "story/defs.toml").write_text('[flags]\nbool = ["seen"]\n')
    write_room(project, "A", objects=[{"type": "interact", "properties": prop(script="x", visible_if="!seen")}])
    (project / "story/a.story").write_text("@x\nend\n")
    maps.build(project, project / "out")
    write_room(project, "A", objects=[{"type": "interact", "properties": prop(script="x", visible_if="!nope")}])
    with pytest.raises(BuildError, match="nope"):
        maps.build(project, project / "out")
