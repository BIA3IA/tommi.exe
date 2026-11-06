#include <unity.h>

#include <string>

#include "../support/story_harness.h"

using namespace harness;

namespace {

void set(engine::GameState& state, const char* name) {
  for (std::size_t i = 0; i < gen::story::kFlagCount; ++i) {
    if (std::strcmp(gen::story::kFlagNames[i].name, name) == 0) {
      state.flags[gen::story::kFlagNames[i].id] = true;
      return;
    }
  }
  TEST_FAIL_MESSAGE(name);
}

void enter(game::StoryRoom& room) {
  TEST_ASSERT_TRUE(room.start_in("AULA", "from_hub"));
  scenes.start(&room);
}

struct Spot {
  const char* name;
  int x, y;
  engine::Facing facing;
};

const Spot spots[] = {
    {"aula_projector", 240, 72, engine::Facing::Up},
    {"aula_lectern", 160, 102, engine::Facing::Up},
    {"aula_sign", 336, 284, engine::Facing::Down},
    {"aula_poster", 432, 220, engine::Facing::Right},
    {"aula_desk_1L", 214, 118, engine::Facing::Left},
    {"aula_desk_1R", 266, 118, engine::Facing::Right},
    {"aula_desk_2L", 214, 166, engine::Facing::Left},
    {"aula_desk_2R", 266, 166, engine::Facing::Right},
    {"aula_desk_3L", 214, 214, engine::Facing::Left},
    {"aula_desk_3R", 266, 214, engine::Facing::Right},
    {"aula_desk_4L", 214, 262, engine::Facing::Left},
    {"aula_desk_4R", 266, 262, engine::Facing::Right},
    {"aula_bia", 48, 198, engine::Facing::Up},
    {"cat", 352, 80, engine::Facing::Right},
};

class WalkableRoom : public game::StoryRoom {
 public:
  using StoryRoom::StoryRoom;
  std::string last_script;

 protected:
  void on_script(const char* script) override {
    last_script = script;
    StoryRoom::on_script(script);
  }
};

void walk(uint8_t buttons) {
  fake::set_buttons(buttons);
  for (int ms = 0; ms < 33; ++ms) input.poll(++now);
  input.update();
  scenes.update(input);
}

}  // namespace

void setUp() { input = engine::Input(); fake::set_buttons(0); }
void tearDown() {}

void test_every_object_answers_from_a_reachable_standing_point() {
  for (const auto& spot : spots) {
    engine::GameState state;
    set(state, "seen_aula_arrival");
    WalkableRoom room(scenes, state, synth);
    enter(room);
    if (spot.x < 64 || spot.x > 416 || spot.y > 272) {
      for (int t = 0; t < 10 && room.player().y() < 286; ++t) walk(platform::BTN_DOWN);
      for (int t = 0; t < 220 && std::abs(room.player().x() - spot.x) > 1; ++t) {
        walk(room.player().x() < spot.x ? platform::BTN_RIGHT : platform::BTN_LEFT);
      }
    }
    for (int t = 0; t < 220 && std::abs(room.player().y() - spot.y) > 1; ++t) {
      walk(room.player().y() < spot.y ? platform::BTN_DOWN : platform::BTN_UP);
    }
    for (int t = 0; t < 220 && std::abs(room.player().x() - spot.x) > 1; ++t) {
      walk(room.player().x() < spot.x ? platform::BTN_RIGHT : platform::BTN_LEFT);
    }
    TEST_ASSERT_INT_WITHIN_MESSAGE(1, spot.x, room.player().x(), spot.name);
    TEST_ASSERT_INT_WITHIN_MESSAGE(1, spot.y, room.player().y(), spot.name);
    room.player().face(spot.facing);
    tick(platform::BTN_A);
    TEST_ASSERT_TRUE_MESSAGE(room.script_running(), spot.name);
    const char* expected = std::strcmp(spot.name, "cat") == 0 ? "cat_interact" :
                           std::strcmp(spot.name, "aula_bia") == 0 ? "bia_aula" : spot.name;
    TEST_ASSERT_EQUAL_STRING(expected, room.last_script.c_str());
    for (int t = 0; t < 10 && !room.dialog().is_open() && !room.choice_menu().is_open(); ++t) tick();
    TEST_ASSERT_TRUE_MESSAGE(room.dialog().is_open() || room.choice_menu().is_open(), spot.name);
  }
}

void test_arrival_once_and_back_door_returns_to_the_hub_passage() {
  engine::GameState state;
  set(state, "seen_hub_arrival");
  game::StoryRoom room(scenes, state, synth);
  enter(room);
  tick();
  TEST_ASSERT_TRUE(room.script_running());
  for (int t = 0; t < 40; ++t) tick();
  tick(platform::BTN_B);
  snapshot(room, "aula_arrival");
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, nullptr, 0));
  TEST_ASSERT_EQUAL(1, flag(state, "seen_aula_arrival"));
  snapshot(room, "aula_room");
  enter(room);
  tick();
  TEST_ASSERT_FALSE(room.script_running());
  for (int t = 0; t < 60 && !scenes.transitioning(); ++t) walk(platform::BTN_DOWN);
  for (int t = 0; t < 120 && scenes.transitioning(); ++t) tick();
  TEST_ASSERT_EQUAL_STRING("HUB", room.room()->name);
  TEST_ASSERT_EQUAL(176, room.player().x());
  TEST_ASSERT_EQUAL(88, room.player().y());
}

void test_hub_passage_requires_memory_two_and_is_reachable() {
  for (bool unlocked : {false, true}) {
    engine::GameState state;
    set(state, "seen_hub_arrival");
    set(state, "seen_aula_arrival");
    if (unlocked) set(state, "memory_2");
    game::StoryRoom room(scenes, state, synth);
    TEST_ASSERT_TRUE(room.start_in("HUB", "start"));
    scenes.start(&room);
    for (int t = 0; t < 100 && room.player().x() > 176; ++t) walk(platform::BTN_LEFT);
    for (int t = 0; t < 150 && room.player().y() > 88; ++t) walk(platform::BTN_UP);
    TEST_ASSERT_INT_WITHIN(2, 176, room.player().x());
    TEST_ASSERT_INT_WITHIN(2, 88, room.player().y());
    tick(platform::BTN_A);
    TEST_ASSERT_TRUE(room.script_running());
    TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, nullptr, 0));
    TEST_ASSERT_EQUAL_STRING(unlocked ? "AULA" : "HUB", room.room()->name);
  }
}

void test_aula_dialogue_and_hub_zero_and_four_seals() {
  engine::GameState state;
  set(state, "seen_aula_arrival");
  set(state, "seen_hub_arrival");
  game::StoryRoom room(scenes, state, synth);
  enter(room);
  room.player().place(266, 214);
  room.player().face(engine::Facing::Right);
  tick(platform::BTN_A);
  for (int t = 0; t < 40; ++t) tick();
  snapshot(room, "aula_desk_dialogue");
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, nullptr, 0));
  TEST_ASSERT_TRUE(room.start_in("HUB", "start"));
  snapshot(room, "hub_four_initial");
  set(state, "memory_1");
  set(state, "memory_2");
  set(state, "memory_aula");
  set(state, "memory_3");
  snapshot(room, "hub_four_complete");
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_every_object_answers_from_a_reachable_standing_point);
  RUN_TEST(test_arrival_once_and_back_door_returns_to_the_hub_passage);
  RUN_TEST(test_hub_passage_requires_memory_two_and_is_reachable);
  RUN_TEST(test_aula_dialogue_and_hub_zero_and_four_seals);
  return UNITY_END();
}
