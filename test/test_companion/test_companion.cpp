#include <unity.h>

#include <cstring>

#include "engine/save.h"
#include "game/companion_room.h"
#include "../support/story_harness.h"

using namespace harness;
using Mood = game::CompanionRoom::Mood;

namespace {

void set_flag(engine::GameState& state, const char* name) {
  for (std::size_t i = 0; i < gen::story::kFlagCount; ++i) {
    if (std::strcmp(gen::story::kFlagNames[i].name, name) == 0) state.flags[gen::story::kFlagNames[i].id] = true;
  }
}

struct World {
  engine::GameState state;
  game::StoryRoom story{scenes, state, synth};
  game::CompanionRoom companion{scenes, state, synth, story};

  World() {
    std::strcpy(state.cat_name, "Pixel");
    set_flag(state, "companion_unlocked");
    set_flag(state, "memory_1");
    story.start_in("HUB", "start");
    scenes.start(&companion);
  }
};

void wait_ticks(int n) {
  for (int i = 0; i < n; ++i) tick();
}

}  // namespace

void setUp() {
  input = engine::Input();
  fake::clear_save();
}
void tearDown() {}

void test_starts_happy_then_idles() {
  World w;
  TEST_ASSERT_EQUAL(static_cast<int>(Mood::Happy), static_cast<int>(w.companion.mood()));
  snapshot(w.companion, "companion_happy");
  wait_ticks(60);
  TEST_ASSERT_EQUAL(static_cast<int>(Mood::Idle), static_cast<int>(w.companion.mood()));
  snapshot(w.companion, "companion_idle");
}

void test_kiss_from_the_menu() {
  World w;
  wait_ticks(60);
  tick(platform::BTN_MENU);
  const int answers[] = {1, 0};  // BIA → CHIEDI UN BACINO
  play(w.companion, answers, 2);
  TEST_ASSERT_EQUAL(static_cast<int>(Mood::Kiss), static_cast<int>(w.companion.mood()));
  snapshot(w.companion, "companion_kiss");
}

void test_falls_asleep_and_wakes_up() {
  World w;
  wait_ticks(30 * 130);
  TEST_ASSERT_EQUAL(static_cast<int>(Mood::Asleep), static_cast<int>(w.companion.mood()));
  snapshot(w.companion, "companion_asleep");
  tick(platform::BTN_B);
  tick();
  TEST_ASSERT_EQUAL(static_cast<int>(Mood::Startled), static_cast<int>(w.companion.mood()));
}

void test_idp_no_makes_it_rain() {
  World w;
  wait_ticks(60);
  w.companion.run("companion_line_1");
  const int no = 1;
  play(w.companion, &no, 1);
  TEST_ASSERT_EQUAL(static_cast<int>(Mood::Rain), static_cast<int>(w.companion.mood()));
  snapshot(w.companion, "companion_rain");
}

void test_talk_says_something() {
  World w;
  wait_ticks(60);
  tick(platform::BTN_MENU);
  const int talk = 0;
  play(w.companion, &talk, 1);
  bool spoke = false;
  for (int i = 0; i < 10 && !spoke; ++i) {
    tick();
    spoke = w.companion.dialog().is_open() || w.companion.choice_menu().is_open();
  }
  TEST_ASSERT_TRUE(spoke);
}

void test_replay_keeps_name_and_unlock_and_starts_the_prologue() {
  World w;
  wait_ticks(60);
  w.companion.run("companion_replay");
  const int yes = 0;
  play(w.companion, &yes, 1);
  wait_ticks(30);
  TEST_ASSERT_EQUAL_PTR(&w.story, scenes.current());
  TEST_ASSERT_TRUE(w.story.script_running());
  TEST_ASSERT_EQUAL_STRING("Pixel", w.state.cat_name);
  TEST_ASSERT_EQUAL(1, flag(w.state, "companion_unlocked"));
  TEST_ASSERT_EQUAL(1, flag(w.state, "replay_active"));
  TEST_ASSERT_EQUAL(0, flag(w.state, "memory_1"));

  engine::GameState saved;
  engine::SavePoint where;
  TEST_ASSERT_TRUE(engine::load_game(saved, where));
  TEST_ASSERT_EQUAL(1, flag(saved, "replay_active"));
}

void test_audio_setting_is_saved_in_companion_and_preserved_by_replay() {
  World w;
  uint8_t samples[512];
  synth.fill(samples, sizeof(samples));
  TEST_ASSERT_TRUE(w.companion.run("companion_sound"));
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(w.companion, nullptr, 0));
  TEST_ASSERT_EQUAL(1, flag(w.state, "audio_muted"));
  engine::GameState saved;
  engine::SavePoint where;
  TEST_ASSERT_TRUE(engine::load_game(saved, where));
  TEST_ASSERT_EQUAL(1, flag(saved, "audio_muted"));
  TEST_ASSERT_EQUAL_STRING("HUB", where.room);
  TEST_ASSERT_TRUE(w.companion.run("companion_replay"));
  const int yes = 0;
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(w.companion, &yes, 1));
  TEST_ASSERT_EQUAL(1, flag(w.state, "audio_muted"));
  TEST_ASSERT_TRUE(engine::load_game(saved, where));
  TEST_ASSERT_EQUAL(1, flag(saved, "audio_muted"));
  TEST_ASSERT_EQUAL(1, flag(saved, "replay_active"));
  TEST_ASSERT_EQUAL(0, flag(saved, "memory_1"));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_starts_happy_then_idles);
  RUN_TEST(test_kiss_from_the_menu);
  RUN_TEST(test_falls_asleep_and_wakes_up);
  RUN_TEST(test_idp_no_makes_it_rain);
  RUN_TEST(test_talk_says_something);
  RUN_TEST(test_replay_keeps_name_and_unlock_and_starts_the_prologue);
  RUN_TEST(test_audio_setting_is_saved_in_companion_and_preserved_by_replay);
  return UNITY_END();
}
