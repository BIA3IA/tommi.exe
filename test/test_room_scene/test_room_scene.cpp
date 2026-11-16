#include <unity.h>

#include <cstring>

#include "engine/room_scene.h"
#include "platform/fake/fake_control.h"

namespace fake = platform::fake;

// Questi test cercano gli oggetti nelle mappe invece di contare sulla loro posizione:
// ridisegnare le stanze in Tiled non li deve rompere.

namespace {

using gen::map::Kind;

engine::SceneManager scenes;
engine::Input input;
uint32_t now = 0;

class ProbeRoom : public engine::RoomScene {
 public:
  ProbeRoom() : RoomScene(scenes, gen::img::sprites_tommi) {}
  const char* last_script = nullptr;
  bool open_dialogue = false;  // i trigger d'arrivo non devono bloccare i test di movimento

 protected:
  // Partita nuova: nessun flag acceso.
  bool condition(const char*) const override { return false; }

  void on_script(const char* script) override {
    last_script = script;
    if (!open_dialogue) return;
    engine::DialogBox::Line line;
    line.text = "ciao";
    say(line);
  }
};

// I tasti restano giù per tutto il tick: camminare usa held(), non pressed().
void tick(uint8_t buttons = 0) {
  fake::set_buttons(buttons);
  for (int ms = 0; ms < 33; ++ms) input.poll(++now);
  input.update();
  scenes.update(input);
}

void hold(uint8_t buttons, int ticks) {
  for (int i = 0; i < ticks; ++i) tick(buttons);
  tick();
}

const gen::map::Object* find(const gen::map::Room* room, Kind kind, const char* actor = nullptr) {
  for (int i = 0; i < room->object_count; ++i) {
    const auto& o = room->objects[i];
    if (o.kind != kind || (o.condition && o.condition[0] != '!')) continue;
    if (actor && (!o.actor || std::strcmp(o.actor, actor) != 0)) continue;
    return &o;
  }
  return nullptr;
}

// Tommi sotto l'NPC, rivolto verso di lui.
void stand_below(ProbeRoom& room, const gen::map::Object& npc) {
  room.player().place(npc.x, npc.y + 24);
  room.player().face(engine::Facing::Up);
}

}  // namespace

void setUp() { input = engine::Input(); fake::set_touch(false); }
void tearDown() {}

void test_walls_stop_the_player() {
  ProbeRoom room;
  TEST_ASSERT_TRUE(room.start_in("HUB", "start"));
  scenes.start(&room);
  hold(platform::BTN_UP, 200);
  TEST_ASSERT_GREATER_THAN(0, room.player().y() - 10);
  const int y = room.player().y();
  hold(platform::BTN_UP, 20);
  TEST_ASSERT_EQUAL(y, room.player().y());
}

void test_talking_to_an_npc_opens_dialogue_and_blocks_movement() {
  ProbeRoom room;
  room.start_in("HUB", "start");
  scenes.start(&room);
  const auto* npc = find(room.room(), Kind::Npc, "bia");
  TEST_ASSERT_NOT_NULL(npc);
  room.open_dialogue = true;
  stand_below(room, *npc);
  hold(platform::BTN_A, 1);
  TEST_ASSERT_EQUAL_STRING(npc->script, room.last_script);
  TEST_ASSERT_TRUE(room.dialog().is_open());

  const int x = room.player().x();
  hold(platform::BTN_LEFT, 10);
  TEST_ASSERT_EQUAL(x, room.player().x());

  // A che chiude il dialogo non deve riaprirlo parlando di nuovo con chi hai davanti.
  hold(platform::BTN_B, 1);
  hold(platform::BTN_A, 1);
  TEST_ASSERT_FALSE(room.dialog().is_open());
}

void test_a_on_the_cat_runs_its_script() {
  for (const char* name : {"HUB", "LIBRARY"}) {
    ProbeRoom room;
    room.start_in(name, "start");
    scenes.start(&room);
    const auto* cat = find(room.room(), Kind::Npc, "cat");
    TEST_ASSERT_NOT_NULL_MESSAGE(cat, name);
    stand_below(room, *cat);
    room.last_script = nullptr;
    hold(platform::BTN_A, 1);
    TEST_ASSERT_EQUAL_STRING_MESSAGE(cat->script, room.last_script, name);
  }
}

void test_exit_moves_to_the_library() {
  ProbeRoom room;
  room.start_in("HUB", "start");
  scenes.start(&room);
  const gen::map::Object* exit = nullptr;
  for (int i = 0; i < room.room()->object_count; ++i) {
    const auto& o = room.room()->objects[i];
    if (o.kind == Kind::Exit && std::strcmp(o.to_room, "LIBRARY") == 0) exit = &o;
  }
  TEST_ASSERT_NOT_NULL(exit);
  // Appena dentro la stanza, all'altezza del varco, poi verso l'uscita.
  room.player().place(exit->x + exit->w + 14, exit->y + exit->h / 2 + 6);
  hold(exit->x < 240 ? platform::BTN_LEFT : platform::BTN_RIGHT, 20);
  hold(0, 40);
  TEST_ASSERT_EQUAL_STRING("LIBRARY", room.room()->name);
}

void test_once_triggers_reset_when_entering_another_room() {
  ProbeRoom room;
  room.start_in("LIBRARY", "from_hub");
  scenes.start(&room);
  tick();
  const char* first = room.last_script;
  TEST_ASSERT_NOT_NULL_MESSAGE(first, "nessun trigger sullo spawn della biblioteca");

  room.start_in("HUB", "start");
  tick();
  room.last_script = nullptr;
  room.start_in("LIBRARY", "from_hub");
  tick();
  TEST_ASSERT_EQUAL_STRING(first, room.last_script);
}

void test_touch_drag_walks_stops_and_respects_walls() {
  ProbeRoom room;
  room.start_in("HUB", "start");
  scenes.start(&room);
  fake::set_touch(false);
  tick();
  const int start_y = room.player().y();
  fake::set_touch(true, room.player().x(), 0);
  for (int i = 0; i < 200; ++i) tick();
  TEST_ASSERT_LESS_THAN(start_y, room.player().y());
  TEST_ASSERT_GREATER_THAN(0, room.player().y() - 10);
  const int wall = room.player().y();
  for (int i = 0; i < 20; ++i) tick();
  TEST_ASSERT_EQUAL(wall, room.player().y());
  fake::set_touch(false);
  for (int i = 0; i < 4; ++i) tick();
  const int stopped = room.player().y();
  for (int i = 0; i < 10; ++i) tick();
  TEST_ASSERT_EQUAL(stopped, room.player().y());
}

void test_short_touch_interacts_without_moving_player() {
  ProbeRoom room;
  room.start_in("HUB", "start");
  scenes.start(&room);
  fake::set_touch(false);
  const auto* npc = find(room.room(), Kind::Npc, "bia");
  TEST_ASSERT_NOT_NULL(npc);
  stand_below(room, *npc);
  const int x = room.player().x(), y = room.player().y();
  fake::set_touch(true, x, y);
  tick();
  fake::set_touch(false);
  for (int i = 0; i < 4; ++i) tick();
  TEST_ASSERT_EQUAL_STRING(npc->script, room.last_script);
  TEST_ASSERT_EQUAL(x, room.player().x());
  TEST_ASSERT_EQUAL(y, room.player().y());
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_touch_drag_walks_stops_and_respects_walls);
  RUN_TEST(test_short_touch_interacts_without_moving_player);
  RUN_TEST(test_walls_stop_the_player);
  RUN_TEST(test_talking_to_an_npc_opens_dialogue_and_blocks_movement);
  RUN_TEST(test_a_on_the_cat_runs_its_script);
  RUN_TEST(test_exit_moves_to_the_library);
  RUN_TEST(test_once_triggers_reset_when_entering_another_room);
  return UNITY_END();
}
