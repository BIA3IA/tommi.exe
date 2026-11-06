#include <unity.h>

#include <cstdlib>
#include <cstring>

#include "../support/story_harness.h"
#include "engine/save.h"

using namespace harness;

namespace {

// Al primo dialogo fa camminare Bia invece di mostrare la battuta: così si vede se lo script aspetta.
class Walker : public game::StoryRoom {
 public:
  using StoryRoom::StoryRoom;
  const char* walk_spawn = nullptr;
  int lines = 0;

 private:
  void dialogue(const engine::ScriptSpeaker*, const char*, const char*) override {
    if (lines++ == 0 && walk_spawn) walk_to("bia", walk_spawn);
  }
};

void set_flag(engine::GameState& state, const char* name, bool value) {
  for (std::size_t i = 0; i < gen::story::kFlagCount; ++i) {
    if (std::strcmp(gen::story::kFlagNames[i].name, name) == 0) {
      state.flags[gen::story::kFlagNames[i].id] = value;
      return;
    }
  }
  TEST_FAIL_MESSAGE(name);
}

const gen::map::Object* bia_object(const char* room) {
  const gen::map::Room* r = gen::map::find(room);
  for (int i = 0; i < r->object_count; ++i) {
    const auto& o = r->objects[i];
    if (o.kind == gen::map::Kind::Npc && std::strcmp(o.actor, "bia") == 0) return &o;
  }
  return nullptr;
}

bool at_map_spot(const engine::Actor& a, const char* room) {
  const auto* o = bia_object(room);
  return o && a.x() == o->x && a.y() == o->y;
}

int distance(const engine::Actor& a, const engine::Actor& b) {
  return std::abs(a.x() - b.x()) + std::abs(a.y() - b.y());
}

// tick() del giocatore automatico rilascia i tasti prima dell'update: per camminare servono tenuti giù.
void step(uint8_t buttons, int ticks) {
  for (int t = 0; t < ticks; ++t) {
    fake::set_buttons(buttons);
    for (int ms = 0; ms < 33; ++ms) input.poll(++now);
    input.update();
    scenes.update(input);
  }
  fake::set_buttons(0);
}

void settle(game::StoryRoom& room) {
  // L'arrivo in una stanza può avviare una scena: la si lascia finire.
  for (int i = 0; i < 5; ++i) tick();
  play(room, nullptr, 0);
}

}  // namespace

void setUp() { fake::clear_save(); }
void tearDown() {}

void test_follow_flag_survives_save_and_load() {
  {
    engine::GameState state;
    set_flag(state, "bia_met", true);
    set_flag(state, "seen_hub_arrival", true);
    game::StoryRoom room(scenes, state, synth);
    TEST_ASSERT_TRUE(room.start_in("HUB", "start"));
    scenes.start(&room);
    settle(room);
    set_flag(state, "bia_following", true);
    room.refresh_follower();
    engine::SavePoint where = {};
    std::snprintf(where.room, sizeof(where.room), "HUB");
    std::snprintf(where.spawn, sizeof(where.spawn), "start");
    TEST_ASSERT_TRUE(engine::save_game(state, where));
  }
  engine::GameState loaded;
  engine::SavePoint where;
  TEST_ASSERT_TRUE(engine::load_game(loaded, where));
  TEST_ASSERT_EQUAL(1, flag(loaded, "bia_following"));
  game::StoryRoom room(scenes, loaded, synth);
  TEST_ASSERT_TRUE(room.start_in(where.room, where.spawn));
  scenes.start(&room);
  engine::Actor* bia = room.find_actor("bia");
  TEST_ASSERT_NOT_NULL(bia);
  TEST_ASSERT_FALSE(at_map_spot(*bia, "HUB"));
  TEST_ASSERT_LESS_OR_EQUAL(engine::RoomScene::kTrail * engine::RoomScene::kSpeed, distance(*bia, room.player()));
}

void test_follow_and_stay_take_effect_in_the_current_room() {
  engine::GameState state;
  set_flag(state, "bia_met", true);
  set_flag(state, "seen_hub_arrival", true);
  game::StoryRoom room(scenes, state, synth);
  room.start_in("HUB", "start");
  scenes.start(&room);
  settle(room);
  engine::Actor* bia = room.find_actor("bia");
  TEST_ASSERT_TRUE(at_map_spot(*bia, "HUB"));

  // Quello che fa "special bia_follow": il flag salvato, poi la stanza lo rilegge.
  set_flag(state, "bia_following", true);
  room.refresh_follower();
  const int x = bia->x(), y = bia->y();
  step(platform::BTN_UP, 25);
  TEST_ASSERT_TRUE(bia->x() != x || bia->y() != y);

  set_flag(state, "bia_following", false);
  room.refresh_follower();
  const int sx = bia->x(), sy = bia->y();
  step(platform::BTN_DOWN, 10);
  TEST_ASSERT_EQUAL(sx, bia->x());
  TEST_ASSERT_EQUAL(sy, bia->y());
}

void test_no_follower_in_the_void() {
  engine::GameState state;
  set_flag(state, "bia_following", true);
  game::StoryRoom room(scenes, state, synth);
  room.start_in("VOID", "center");
  scenes.start(&room);
  engine::Actor* bia = room.find_actor("bia");
  if (bia) TEST_ASSERT_TRUE(at_map_spot(*bia, "VOID"));
}

void test_talking_to_the_follower_runs_her_script_and_she_waits() {
  engine::GameState state;
  set_flag(state, "bia_met", true);
  set_flag(state, "seen_hub_arrival", true);
  set_flag(state, "bia_following", true);
  game::StoryRoom room(scenes, state, synth);
  room.start_in("HUB", "start");
  scenes.start(&room);
  settle(room);
  engine::Actor* bia = room.find_actor("bia");
  step(platform::BTN_UP, 20);
  for (int i = 0; i < 5; ++i) tick();
  step(platform::BTN_DOWN, 1);  // si gira verso di lei
  for (int i = 0; i < 3; ++i) tick();
  TEST_ASSERT_FALSE(room.script_running());
  tick(platform::BTN_A);
  TEST_ASSERT_TRUE(room.script_running());
  const int x = bia->x(), y = bia->y();
  step(platform::BTN_UP, 10);
  TEST_ASSERT_EQUAL(x, bia->x());
  TEST_ASSERT_EQUAL(y, bia->y());
}

void test_script_waits_until_the_walk_arrives() {
  engine::GameState state;
  set_flag(state, "bia_met", true);
  set_flag(state, "seen_hub_arrival", true);
  set_flag(state, "bia_met", false);  // il primo incontro comincia con una battuta
  Walker room(scenes, state, synth);
  room.start_in("HUB", "start");
  scenes.start(&room);
  settle(room);
  const gen::map::Object* spawn = room.find_spawn("start");
  TEST_ASSERT_NOT_NULL(spawn);
  room.walk_spawn = "start";
  room.lines = 0;
  TEST_ASSERT_TRUE(room.run(bia_object("HUB")->script));
  tick();
  TEST_ASSERT_EQUAL(1, room.lines);
  engine::Actor* bia = room.find_actor("bia");
  for (int i = 0; i < 5; ++i) {
    tick();
    TEST_ASSERT_TRUE(room.walking());
    TEST_ASSERT_EQUAL(1, room.lines);
    TEST_ASSERT_TRUE(room.script_running());
  }
  for (int i = 0; i < 300 && room.walking(); ++i) tick();
  TEST_ASSERT_FALSE(room.walking());
  TEST_ASSERT_EQUAL(spawn->x, bia->x());
  TEST_ASSERT_EQUAL(spawn->y, bia->y());
  tick();
  TEST_ASSERT_TRUE(room.lines > 1 || room.choice_menu().is_open() || !room.script_running());
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_follow_flag_survives_save_and_load);
  RUN_TEST(test_follow_and_stay_take_effect_in_the_current_room);
  RUN_TEST(test_no_follower_in_the_void);
  RUN_TEST(test_talking_to_the_follower_runs_her_script_and_she_waits);
  RUN_TEST(test_script_waits_until_the_walk_arrives);
  return UNITY_END();
}
