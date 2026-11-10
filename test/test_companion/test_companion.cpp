#include <unity.h>

#include <cstring>

#include "engine/save.h"
#include "game/companion_room.h"
#include "../support/story_harness.h"

using namespace harness;
using Mood = game::CompanionRoom::Mood;

namespace {

struct World {
  engine::GameState state;
  game::StoryRoom story{scenes, state, synth};
  game::CompanionRoom companion{scenes, state, synth, story};

  World() {
    std::strcpy(state.cat_name, "Pixel");
    set(state, "companion_unlocked");
    set(state, "memory_1");
    story.start_in("HUB", "start");
    scenes.start(&companion);
  }
};

void wait_ticks(int n) {
  for (int i = 0; i < n; ++i) tick();
}

int prologue_eye_pixels(game::StoryRoom& story) {
  LGFX_Sprite band;
  band.setColorDepth(16);
  band.createSprite(engine::Canvas::kWidth, 64);
  engine::Canvas canvas(band, 96);
  story.draw(canvas);
  int count = 0;
  for (int y = 110; y < 150; ++y) {
    for (int x = 176; x < 304; ++x) count += canvas.row(y)[x] != 0;
  }
  return count;
}

constexpr int kLeftEyeX = 160;
constexpr int kEyesY = 110;

}  // namespace

void setUp() {
  input = engine::Input();
  fake::set_touch(false);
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

void test_unanswered_choice_sleeps_and_wakes_without_selecting_an_answer() {
  World w;
  wait_ticks(60);
  TEST_ASSERT_TRUE(w.companion.run("companion_line_1"));
  for (int t = 0; t < 300 && !w.companion.choice_menu().is_open(); ++t) {
    tick(w.companion.dialog().is_open() && w.companion.dialog().page_complete() ? platform::BTN_A : platform::BTN_B);
  }
  TEST_ASSERT_TRUE(w.companion.choice_menu().is_open());
  tick(platform::BTN_RIGHT);
  TEST_ASSERT_EQUAL(1, w.companion.choice_menu().selected());
  wait_ticks(30 * 130);
  TEST_ASSERT_EQUAL(static_cast<int>(Mood::Asleep), static_cast<int>(w.companion.mood()));
  TEST_ASSERT_TRUE(w.companion.choice_menu().is_open());
  TEST_ASSERT_EQUAL(40, fake::backlight());

  tick(platform::BTN_A);  // Sveglia soltanto: la risposta rimane da confermare.
  TEST_ASSERT_EQUAL(static_cast<int>(Mood::Startled), static_cast<int>(w.companion.mood()));
  TEST_ASSERT_TRUE(w.companion.choice_menu().is_open());
  TEST_ASSERT_EQUAL(255, fake::backlight());
  TEST_ASSERT_EQUAL(1, w.companion.choice_menu().selected());
  tick(platform::BTN_A);
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(w.companion, nullptr, 0));
  TEST_ASSERT_EQUAL(static_cast<int>(Mood::Rain), static_cast<int>(w.companion.mood()));
}

void test_navigating_a_choice_counts_as_activity() {
  World w;
  wait_ticks(60);
  TEST_ASSERT_TRUE(w.companion.run("companion_line_1"));
  for (int t = 0; t < 300 && !w.companion.choice_menu().is_open(); ++t) {
    tick(w.companion.dialog().is_open() && w.companion.dialog().page_complete() ? platform::BTN_A : platform::BTN_B);
  }
  TEST_ASSERT_TRUE(w.companion.choice_menu().is_open());
  for (int i = 0; i < 5; ++i) {
    wait_ticks(30 * 45);
    tick(i % 2 ? platform::BTN_LEFT : platform::BTN_RIGHT);
  }
  TEST_ASSERT_TRUE(w.companion.choice_menu().is_open());
  TEST_ASSERT_NOT_EQUAL(static_cast<int>(Mood::Asleep), static_cast<int>(w.companion.mood()));
  TEST_ASSERT_NOT_EQUAL(static_cast<int>(Mood::Sleepy), static_cast<int>(w.companion.mood()));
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

void test_replay_starts_in_the_same_darkness_as_the_first_prologue() {
  {
    engine::GameState state;
    game::StoryRoom first(scenes, state, synth);
    first.start_in("VOID", "center");
    scenes.start(&first);
    TEST_ASSERT_TRUE(first.run("boot"));
    tick();
    TEST_ASSERT_EQUAL(0, prologue_eye_pixels(first));
  }

  World w;
  set(w.state, "audio_muted");
  w.story.set_companion(&w.companion);
  scenes.start(&w.story);
  TEST_ASSERT_TRUE(w.story.run("finale_credits"));
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(w.story, nullptr, 0));
  wait_ticks(30);
  TEST_ASSERT_EQUAL_PTR(&w.companion, scenes.current());
  TEST_ASSERT_GREATER_THAN(0, prologue_eye_pixels(w.story));

  TEST_ASSERT_TRUE(w.companion.run("companion_replay"));
  const int yes = 0;
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(w.companion, &yes, 1));
  wait_ticks(30);
  TEST_ASSERT_EQUAL_PTR(&w.story, scenes.current());
  TEST_ASSERT_TRUE(w.story.script_running());
  TEST_ASSERT_EQUAL(0, prologue_eye_pixels(w.story));
  TEST_ASSERT_EQUAL_STRING("Pixel", w.state.cat_name);
  TEST_ASSERT_EQUAL(1, flag(w.state, "companion_unlocked"));
  TEST_ASSERT_EQUAL(1, flag(w.state, "audio_muted"));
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

void test_petting_the_eyes_makes_it_happy() {
  World w;
  wait_ticks(60);
  TEST_ASSERT_EQUAL(static_cast<int>(Mood::Idle), static_cast<int>(w.companion.mood()));
  tap(kLeftEyeX, kEyesY);
  TEST_ASSERT_EQUAL(static_cast<int>(Mood::Happy), static_cast<int>(w.companion.mood()));
  wait_ticks(60);
  TEST_ASSERT_EQUAL(static_cast<int>(Mood::Idle), static_cast<int>(w.companion.mood()));
  tap(240, 70);  // tra i due occhi, appena sopra
  TEST_ASSERT_EQUAL(static_cast<int>(Mood::Happy), static_cast<int>(w.companion.mood()));
}

void test_tap_away_from_the_eyes_does_nothing() {
  World w;
  wait_ticks(60);
  tap(20, 300);
  tap(240, 220);
  TEST_ASSERT_EQUAL(static_cast<int>(Mood::Idle), static_cast<int>(w.companion.mood()));
}

void test_petting_wakes_it_up_happy() {
  World w;
  wait_ticks(30 * 130);
  TEST_ASSERT_EQUAL(static_cast<int>(Mood::Asleep), static_cast<int>(w.companion.mood()));
  tap(320, 120);
  TEST_ASSERT_EQUAL(static_cast<int>(Mood::Happy), static_cast<int>(w.companion.mood()));
  wait_ticks(60);
  TEST_ASSERT_EQUAL(static_cast<int>(Mood::Idle), static_cast<int>(w.companion.mood()));
}

void test_tap_on_the_eyes_is_ignored_while_the_menu_is_open() {
  World w;
  wait_ticks(60);
  tick(platform::BTN_MENU);
  tick();
  TEST_ASSERT_TRUE(w.companion.dialog().is_open());
  tap(kLeftEyeX, kEyesY);
  TEST_ASSERT_NOT_EQUAL(static_cast<int>(Mood::Happy), static_cast<int>(w.companion.mood()));
  for (int i = 0; i < 30 && !w.companion.choice_menu().is_open(); ++i) tick(i % 2 ? 0 : platform::BTN_A);
  TEST_ASSERT_TRUE(w.companion.choice_menu().is_open());
  tap(kLeftEyeX, kEyesY);
  TEST_ASSERT_TRUE(w.companion.choice_menu().is_open());
  TEST_ASSERT_NOT_EQUAL(static_cast<int>(Mood::Happy), static_cast<int>(w.companion.mood()));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_starts_happy_then_idles);
  RUN_TEST(test_kiss_from_the_menu);
  RUN_TEST(test_falls_asleep_and_wakes_up);
  RUN_TEST(test_idp_no_makes_it_rain);
  RUN_TEST(test_unanswered_choice_sleeps_and_wakes_without_selecting_an_answer);
  RUN_TEST(test_navigating_a_choice_counts_as_activity);
  RUN_TEST(test_talk_says_something);
  RUN_TEST(test_replay_keeps_name_and_unlock_and_starts_the_prologue);
  RUN_TEST(test_replay_starts_in_the_same_darkness_as_the_first_prologue);
  RUN_TEST(test_audio_setting_is_saved_in_companion_and_preserved_by_replay);
  RUN_TEST(test_petting_the_eyes_makes_it_happy);
  RUN_TEST(test_tap_away_from_the_eyes_does_nothing);
  RUN_TEST(test_petting_wakes_it_up_happy);
  RUN_TEST(test_tap_on_the_eyes_is_ignored_while_the_menu_is_open);
  return UNITY_END();
}
