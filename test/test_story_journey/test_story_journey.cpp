#include <unity.h>

#include <cstring>

#include "engine/save.h"
#include "../support/story_harness.h"

using namespace harness;

namespace {

void set_flag(engine::GameState& state, const char* name) {
  for (std::size_t i = 0; i < gen::story::kFlagCount; ++i) {
    if (std::strcmp(gen::story::kFlagNames[i].name, name) == 0) {
      state.flags[gen::story::kFlagNames[i].id] = true;
      return;
    }
  }
  TEST_FAIL_MESSAGE(name);
}

void finish(game::StoryRoom& room, const int* answers = nullptr, int count = 0) {
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, answers, count));
  for (int i = 0; scenes.transitioning() && i < 120; ++i) tick();
  TEST_ASSERT_FALSE(scenes.transitioning());
}

void passage(game::StoryRoom& room, int x, int y, engine::Facing facing) {
  room.player().place(x, y);
  room.player().face(facing);
  tick(platform::BTN_A);
  finish(room);
}

void touch(game::StoryRoom& room, const char* name) {
  for (int i = 0; i < room.room()->object_count; ++i) {
    const auto& o = room.room()->objects[i];
    if (std::strcmp(o.name, name) != 0) continue;
    room.player().place(o.x + o.w / 2, o.y + o.h / 2);
    tick();
    finish(room);
    return;
  }
  TEST_FAIL_MESSAGE(name);
}

void saved_in(const char* room_name, const char* memory) {
  engine::GameState saved;
  engine::SavePoint where;
  TEST_ASSERT_TRUE(engine::load_game(saved, where));
  TEST_ASSERT_EQUAL_STRING(room_name, where.room);
  TEST_ASSERT_EQUAL(1, flag(saved, memory));
}

}  // namespace

void setUp() {
  input = engine::Input();
  fake::clear_save();
}
void tearDown() {}

void test_passages_stay_locked_until_their_seals() {
  engine::GameState state;
  set_flag(state, "seen_hub_arrival");
  game::StoryRoom room(scenes, state, synth);
  TEST_ASSERT_TRUE(room.start_in("HUB", "start"));
  scenes.start(&room);

  passage(room, 436, 200, engine::Facing::Right);
  TEST_ASSERT_EQUAL_STRING("HUB", room.room()->name);
  passage(room, 240, 286, engine::Facing::Down);
  TEST_ASSERT_EQUAL_STRING("HUB", room.room()->name);
  set_flag(state, "memory_1");
  passage(room, 240, 286, engine::Facing::Down);
  TEST_ASSERT_EQUAL_STRING("HUB", room.room()->name);
  TEST_ASSERT_EQUAL(0, flag(state, "seen_station_arrival"));
  TEST_ASSERT_EQUAL(0, flag(state, "seen_observer_arrival"));
}

void test_three_memories_connect_through_the_hub_and_survive_reload() {
  engine::GameState state;
  set_flag(state, "seen_hub_arrival");
  game::StoryRoom room(scenes, state, synth);
  TEST_ASSERT_TRUE(room.start_in("LIBRARY", "from_hub"));
  scenes.start(&room);
  tick();
  finish(room);
  const int librarian = 1;
  TEST_ASSERT_TRUE(room.run("library_accuse"));
  finish(room, &librarian, 1);
  TEST_ASSERT_EQUAL(1, flag(state, "memory_1"));
  touch(room, "to_hub");
  TEST_ASSERT_EQUAL_STRING("HUB", room.room()->name);
  tick();
  finish(room);

  passage(room, 436, 200, engine::Facing::Right);
  TEST_ASSERT_EQUAL_STRING("STATION", room.room()->name);
  tick();
  finish(room);
  TEST_ASSERT_EQUAL(1, flag(state, "seen_station_arrival"));
  saved_in("STATION", "memory_1");
  const int cards[] = {0, 1, 2, 1, 0};
  TEST_ASSERT_TRUE(room.run("station_cards"));
  finish(room, cards, 5);
  TEST_ASSERT_EQUAL(1, flag(state, "memory_2"));
  TEST_ASSERT_EQUAL(1, flag(state, "cat_drawing"));
  TEST_ASSERT_EQUAL(1, flag(state, "saw_heart"));
  saved_in("STATION", "memory_2");
  touch(room, "station_exit");
  TEST_ASSERT_EQUAL_STRING("HUB", room.room()->name);
  tick();
  finish(room);
  TEST_ASSERT_EQUAL(1, flag(state, "seen_hub_return_2"));

  passage(room, 240, 286, engine::Facing::Down);
  TEST_ASSERT_EQUAL_STRING("OBSERVER", room.room()->name);
  tick();
  finish(room);
  TEST_ASSERT_EQUAL(1, flag(state, "seen_observer_arrival"));
  const int monitors[] = {1, 0};
  TEST_ASSERT_TRUE(room.run("observer_monitors"));
  finish(room, monitors, 2);
  TEST_ASSERT_EQUAL(1, flag(state, "memory_3"));
  TEST_ASSERT_EQUAL(1, flag(state, "kiss_3"));
  saved_in("OBSERVER", "memory_3");
  touch(room, "observer_exit");
  touch(room, "to_hub");
  TEST_ASSERT_EQUAL_STRING("HUB", room.room()->name);
  saved_in("HUB", "kiss_3");

  engine::GameState restored;
  engine::SavePoint where;
  TEST_ASSERT_TRUE(engine::load_game(restored, where));
  game::StoryRoom restarted(scenes, restored, synth);
  TEST_ASSERT_TRUE(restarted.start_in(where.room, where.spawn));
  scenes.start(&restarted);
  for (const char* memory : {"memory_1", "memory_2", "memory_3", "cat_drawing", "kiss_3"}) {
    TEST_ASSERT_EQUAL(1, flag(restored, memory));
  }
  TEST_ASSERT_TRUE(restarted.run("hub_door"));
  // Il finale ha la sua suite: qui basta verificare che la porta lo avvii.
  for (int i = 0; i < 1800 && std::strcmp(restarted.room()->name, "VOID") != 0; ++i) {
    if (restarted.dialog().is_open()) {
      tick(restarted.dialog().page_complete() ? platform::BTN_A : platform::BTN_B);
    } else {
      tick(restarted.choice_menu().is_open() ? platform::BTN_A : 0);
    }
  }
  TEST_ASSERT_EQUAL_STRING("VOID", restarted.room()->name);
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_passages_stay_locked_until_their_seals);
  RUN_TEST(test_three_memories_connect_through_the_hub_and_survive_reload);
  return UNITY_END();
}
