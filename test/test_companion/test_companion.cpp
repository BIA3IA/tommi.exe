#include <unity.h>

#include <cstring>
#include <vector>
#include <string>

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

constexpr int kLeftEyeX = 155;
constexpr int kEyesY = 140;

// Il dito appoggiato che scorre: un tick per posizione, senza staccarlo.
void drag(const int (*points)[2], int count) {
  for (int k = 0; k < count; ++k) {
    fake::set_touch(true, points[k][0], points[k][1]);
    for (int ms = 0; ms < 33; ++ms) input.poll(++now);
    input.update();
    scenes.update(input);
  }
  fake::set_touch(false);
  tick();
}

// Dito fermo in (x, y) per qualche tick; con flicker il contatto salta per 20 ms a ogni tick,
// come fa il touch resistivo della scheda.
void hold_finger(int x, int y, int ticks, bool flicker) {
  for (int k = 0; k < ticks; ++k) {
    fake::set_touch(true, x, y);
    for (int ms = 0; ms < 13; ++ms) input.poll(++now);
    if (flicker) {
      fake::set_touch(false);
      for (int ms = 0; ms < 20; ++ms) input.poll(++now);
      fake::set_touch(true, x, y);
    }
    input.update();
    scenes.update(input);
  }
}

int pets(const engine::GameState& state) { return counter(state, "companion_pets"); }

class Listener : public game::CompanionRoom {
 public:
  using CompanionRoom::CompanionRoom;
  std::vector<std::string> lines;

 private:
  void dialogue(const engine::ScriptSpeaker*, const char*, const char* text) override { lines.emplace_back(text); }
};

// 17 B di fila, poi si chiude quello che il gatto stava dicendo: l'easter egg parte dopo.
void press_for_egg(game::CompanionRoom& cat) {
  for (int i = 0; i < game::CompanionRoom::kEggPresses; ++i) tick(platform::BTN_B);
  for (int i = 0; i < 60 && cat.mood() != Mood::Rainbow; ++i) {
    if (cat.script_running()) play(cat, nullptr, 0);
    else tick();
  }
}

// Ritorna la frase detta dopo la sfumatura viola.
std::string trigger_egg(Listener& cat) {
  press_for_egg(cat);
  TEST_ASSERT_EQUAL(static_cast<int>(Mood::Rainbow), static_cast<int>(cat.mood()));
  const std::size_t before = cat.lines.size();
  for (int i = 0; i < game::CompanionRoom::kEggTicks + 10 && cat.mood() == Mood::Rainbow; ++i) tick();
  play(cat, nullptr, 0);
  TEST_ASSERT_EQUAL(before + 1, cat.lines.size());
  return cat.lines.back();
}

}  // namespace

void setUp() {
  input = engine::Input();
  fake::set_touch(false);
  fake::set_charger(false);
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
  wait_ticks(static_cast<int>(game::CompanionRoom::kAsleepAfter) + 30 * 10);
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
  wait_ticks(static_cast<int>(game::CompanionRoom::kAsleepAfter) + 30 * 10);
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
  tap(240, 80);  // tra i due occhi, appena sopra
  TEST_ASSERT_EQUAL(static_cast<int>(Mood::Happy), static_cast<int>(w.companion.mood()));
}

void test_tap_away_from_the_eyes_does_nothing() {
  World w;
  wait_ticks(60);
  tap(20, 300);
  tap(240, 260);
  TEST_ASSERT_EQUAL(static_cast<int>(Mood::Idle), static_cast<int>(w.companion.mood()));
}

void test_petting_wakes_it_up_happy() {
  World w;
  wait_ticks(static_cast<int>(game::CompanionRoom::kAsleepAfter) + 30 * 10);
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

// B è una carezza: occhi chiusi contenti, fusa, contatore; alla decima il gatto lo dice.
void test_b_pets_and_counts_up_to_a_milestone() {
  World w;
  wait_ticks(60);
  tick(platform::BTN_B);
  TEST_ASSERT_EQUAL(static_cast<int>(Mood::Content), static_cast<int>(w.companion.mood()));
  TEST_ASSERT_EQUAL(1, pets(w.state));
  snapshot(w.companion, "companion_petted");
  for (int i = 1; i < 10; ++i) {
    wait_ticks(50);
    play(w.companion, nullptr, 0);
    tick(platform::BTN_B);
  }
  TEST_ASSERT_EQUAL(10, pets(w.state));
  TEST_ASSERT_TRUE(w.companion.script_running());
  engine::GameState saved;
  engine::SavePoint where;
  TEST_ASSERT_TRUE(engine::load_game(saved, where));
  TEST_ASSERT_EQUAL(10, counter(saved, "companion_pets"));
}

// Strofinare il dito sugli occhi è una carezza; toccare lontano dagli occhi no.
void test_rubbing_the_eyes_with_a_finger_pets() {
  World w;
  wait_ticks(60);
  int rub[24][2];
  for (int k = 0; k < 24; ++k) rub[k][0] = k % 2 ? 140 : 190, rub[k][1] = kEyesY;
  drag(rub, 24);
  TEST_ASSERT_EQUAL(1, pets(w.state));
  int far[24][2];
  for (int k = 0; k < 24; ++k) far[k][0] = k % 2 ? 20 : 70, far[k][1] = 300;
  wait_ticks(60);
  play(w.companion, nullptr, 0);
  drag(far, 24);
  TEST_ASSERT_EQUAL(1, pets(w.state));
}

// A fa dire qualcosa al gatto.
void test_a_makes_the_cat_say_something() {
  World w;
  wait_ticks(60);
  tick(platform::BTN_A);
  TEST_ASSERT_TRUE(w.companion.script_running());
}

// 17 B in fretta: gli occhi vanno sul viola e tornano, poi una frase strana. Piano non succede,
// e 17 A fanno solo parlare il gatto.
void test_seventeen_quick_b_presses_turn_the_eyes_purple() {
  World w;
  wait_ticks(60);
  press_for_egg(w.companion);
  TEST_ASSERT_EQUAL(static_cast<int>(Mood::Rainbow), static_cast<int>(w.companion.mood()));
  wait_ticks(game::CompanionRoom::kEggTicks / 2);
  snapshot(w.companion, "companion_purple");
  wait_ticks(game::CompanionRoom::kEggTicks / 2 + 2);
  TEST_ASSERT_TRUE(w.companion.script_running());

  World slow;
  wait_ticks(60);
  for (int i = 0; i < game::CompanionRoom::kEggPresses; ++i) {
    tick(platform::BTN_B);
    play(slow.companion, nullptr, 0);
    wait_ticks(game::CompanionRoom::kEggWindow / 4);
  }
  TEST_ASSERT_NOT_EQUAL(static_cast<int>(Mood::Rainbow), static_cast<int>(slow.companion.mood()));

  World talky;
  wait_ticks(60);
  for (int i = 0; i < game::CompanionRoom::kEggPresses + 3; ++i) tick(platform::BTN_A);
  for (int i = 0; i < 60; ++i) {
    TEST_ASSERT_NOT_EQUAL(static_cast<int>(Mood::Rainbow), static_cast<int>(talky.companion.mood()));
    if (talky.companion.script_running()) play(talky.companion, nullptr, 0);
    else tick();
  }
}

// Dal menu si torna a camminare nella stanza centrale; la porta grande riporta dal gatto.
void test_visit_the_game_and_come_back_through_the_door() {
  World w;
  w.story.set_companion(&w.companion);  // come in main.cpp
  set(w.state, "story_completed");
  wait_ticks(60);
  TEST_ASSERT_TRUE(w.companion.run("companion_visit"));
  play(w.companion, nullptr, 0);
  for (int i = 0; i < 40 && scenes.current() != &w.story; ++i) tick();
  TEST_ASSERT_TRUE(scenes.current() == &w.story);
  TEST_ASSERT_EQUAL_STRING("HUB", w.story.room()->name);
  TEST_ASSERT_TRUE(w.story.run("hub_door"));
  const int home = 0;
  play(w.story, &home, 1);
  for (int i = 0; i < 40 && scenes.current() != &w.companion; ++i) tick();
  TEST_ASSERT_TRUE(scenes.current() == &w.companion);
}

// Lasciato solo non dorme subito: per minuti si guarda in giro, segue moscerini, sonnecchia.
void test_left_alone_it_keeps_busy_before_sleeping() {
  World w;
  bool busy = false;
  int flying = 0;
  for (int t = 0; t < 30 * 120; ++t) {
    tick();
    const Mood m = w.companion.mood();
    TEST_ASSERT_NOT_EQUAL(static_cast<int>(Mood::Asleep), static_cast<int>(m));
    if (m == Mood::LookAround || m == Mood::Fly || m == Mood::SlowBlink || m == Mood::Sleepy) busy = true;
    flying = m == Mood::Fly ? flying + 1 : 0;
    if (flying == game::CompanionRoom::kFlyTicks / 2) snapshot(w.companion, "companion_fly");
  }
  TEST_ASSERT_TRUE(busy);
}

// Le frasi dell'easter egg girano a caso, ma nessuna torna prima che siano uscite tutte.
void test_easter_egg_lines_do_not_repeat_until_all_are_said() {
  engine::GameState state;
  std::strcpy(state.cat_name, "Pixel");
  set(state, "companion_unlocked");
  game::StoryRoom story{scenes, state, synth};
  Listener cat{scenes, state, synth, story};
  story.start_in("HUB", "start");
  scenes.start(&cat);
  wait_ticks(60);
  std::vector<std::string> said;
  for (int round = 0; round < 12; ++round) {
    said.push_back(trigger_egg(cat));
    wait_ticks(30);
  }
  for (std::size_t i = 0; i < said.size(); ++i) {
    for (std::size_t j = i + 1; j < said.size(); ++j) TEST_ASSERT_TRUE_MESSAGE(said[i] != said[j], said[i].c_str());
  }
}

// Col caricatore attaccato non dorme mai, neanche un pisolino, e lo schermo resta al massimo.
// Attaccandolo mentre dorme, si sveglia.
void test_on_the_charger_it_never_sleeps() {
  fake::set_charger(true);
  World w;
  for (int t = 0; t < static_cast<int>(game::CompanionRoom::kAsleepAfter) + 30 * 30; ++t) {
    tick();
    const Mood m = w.companion.mood();
    TEST_ASSERT_NOT_EQUAL(static_cast<int>(Mood::Asleep), static_cast<int>(m));
    TEST_ASSERT_NOT_EQUAL(static_cast<int>(Mood::Sleepy), static_cast<int>(m));
  }
  TEST_ASSERT_EQUAL(255, fake::backlight());

  fake::set_charger(false);
  World unplugged;
  wait_ticks(static_cast<int>(game::CompanionRoom::kAsleepAfter) + 30 * 10);
  TEST_ASSERT_EQUAL(static_cast<int>(Mood::Asleep), static_cast<int>(unplugged.companion.mood()));
  TEST_ASSERT_LESS_THAN(255, fake::backlight());
  fake::set_charger(true);
  wait_ticks(2);
  TEST_ASSERT_NOT_EQUAL(static_cast<int>(Mood::Asleep), static_cast<int>(unplugged.companion.mood()));
  TEST_ASSERT_EQUAL(255, fake::backlight());
}

// Il dito appoggiato: gli occhi restano aperti e lo guardano, a destra o a sinistra.
// Anche se il contatto salta per qualche millisecondo, non diventano felici a ogni salto.
void test_eyes_follow_a_resting_finger() {
  World w;
  wait_ticks(60);
  hold_finger(kLeftEyeX - 40, kEyesY, 20, true);
  TEST_ASSERT_EQUAL(static_cast<int>(Mood::Idle), static_cast<int>(w.companion.mood()));
  const auto left = capture(w.companion);
  hold_finger(480 - 20, kEyesY, 20, true);
  TEST_ASSERT_EQUAL(static_cast<int>(Mood::Idle), static_cast<int>(w.companion.mood()));
  const auto right = capture(w.companion);
  fake::set_touch(false);
  tick();
  // Le pupille si sono spostate: cambia l'interno dell'occhio sinistro.
  int moved = 0;
  for (int y = kEyesY - 30; y < kEyesY + 30; ++y) {
    for (int x = kLeftEyeX - 40; x < kLeftEyeX + 40; ++x) moved += left[y * 480 + x] != right[y * 480 + x];
  }
  TEST_ASSERT_GREATER_THAN(200, moved);
}

// Premendo A esce una frase dopo l'altra: nessuna torna prima che siano uscite tutte, anche
// oltre le 32 (il mazzo arriva a 64).
void test_a_goes_through_every_line_before_repeating() {
  engine::GameState state;
  std::strcpy(state.cat_name, "Pixel");
  for (const char* f : {"companion_unlocked", "showed_drawing", "library_bookmark", "station_ticket", "read_access_log"}) {
    set(state, f);
  }
  game::StoryRoom story{scenes, state, synth};
  Listener cat{scenes, state, synth, story};
  story.start_in("HUB", "start");
  scenes.start(&cat);
  wait_ticks(60);
  int count = 0;
  for (std::size_t i = 0; i < gen::story::kLabelCount; ++i) {
    count += std::strncmp(gen::story::kLabels[i].name, "companion_line_", 15) == 0;
  }
  TEST_ASSERT_GREATER_THAN(32, count);
  std::vector<std::string> first;
  for (int i = 0; i < count; ++i) {
    const std::size_t before = cat.lines.size();
    tick(platform::BTN_A);
    for (int t = 0; t < 120 && (cat.script_running() || cat.choice_menu().is_open()); ++t) {
      tick(cat.choice_menu().is_open() ? platform::BTN_A : 0);
    }
    TEST_ASSERT_GREATER_THAN(before, cat.lines.size());
    first.push_back(cat.lines[before]);
    wait_ticks(5);
  }
  for (std::size_t i = 0; i < first.size(); ++i) {
    for (std::size_t j = i + 1; j < first.size(); ++j) TEST_ASSERT_TRUE_MESSAGE(first[i] != first[j], first[i].c_str());
  }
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
  RUN_TEST(test_b_pets_and_counts_up_to_a_milestone);
  RUN_TEST(test_rubbing_the_eyes_with_a_finger_pets);
  RUN_TEST(test_eyes_follow_a_resting_finger);
  RUN_TEST(test_a_makes_the_cat_say_something);
  RUN_TEST(test_a_goes_through_every_line_before_repeating);
  RUN_TEST(test_seventeen_quick_b_presses_turn_the_eyes_purple);
  RUN_TEST(test_visit_the_game_and_come_back_through_the_door);
  RUN_TEST(test_left_alone_it_keeps_busy_before_sleeping);
  RUN_TEST(test_easter_egg_lines_do_not_repeat_until_all_are_said);
  RUN_TEST(test_on_the_charger_it_never_sleeps);
  return UNITY_END();
}
