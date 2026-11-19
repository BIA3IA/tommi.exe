#include <unity.h>

#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>
#include <string>

#include "engine/save.h"
#include "game/cat_face.h"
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

int face_rim_pixels(const harness::Frame& frame) {
  const uint16_t rim = static_cast<uint16_t>((game::cat_face::kRim >> 8) | (game::cat_face::kRim << 8));
  int count = 0;
  for (uint16_t pixel : frame) count += pixel == rim;
  return count;
}

void advance_story(game::StoryRoom& room) {
  if (room.choice_menu().is_open() || (room.dialog().is_open() && room.dialog().page_complete())) {
    tick(platform::BTN_A);
  } else {
    tick(room.dialog().is_open() ? platform::BTN_B : 0);
  }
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

constexpr int kLeftEyeX = 135;
constexpr int kEyesY = 150;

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

int pupil_center(const Frame& frame, bool vertical) {
  int total = 0, count = 0;
  for (int y = kEyesY - 60; y < kEyesY + 60; ++y) {
    for (int x = kLeftEyeX - 68; x < kLeftEyeX + 68; ++x) {
      if (frame[y * 480 + x] != 0x4108) continue;  // RGB565 0x0841, con byte scambiati.
      total += vertical ? y : x;
      ++count;
    }
  }
  TEST_ASSERT_GREATER_THAN(100, count);
  return total / count;
}

// Righe con almeno un pixel acceso in [from, to): la prima, l'ultima e quanti pixel in tutto.
struct Lit {
  int first = -1, last = -1, count = 0;
};

Lit lit_rows(const Frame& frame, int from, int to) {
  Lit lit;
  for (int y = from; y < to; ++y) {
    for (int x = 0; x < 480; ++x) {
      if (frame[y * 480 + x] == 0) continue;
      if (lit.first < 0) lit.first = y;
      lit.last = y;
      ++lit.count;
    }
  }
  return lit;
}

// Tutto il muso visto da fermo sta in [from, to), e la fascia di margine verso il riquadro è nera.
void expect_whole_face_in(const Frame& frame, const Lit& idle, int from, int to, int margin_from, int margin_to) {
  TEST_ASSERT_EQUAL_MESSAGE(idle.count, lit_rows(frame, from, to).count, "il muso non è tutto fuori dal riquadro");
  TEST_ASSERT_EQUAL_MESSAGE(0, lit_rows(frame, margin_from, margin_to).count, "il muso tocca il riquadro");
}

// Un tick alla volta finché il riquadro è aperto (o chiuso): la riga più alta del muso a ogni tick.
std::vector<int> face_tops(game::CompanionRoom& cat, int ticks, int below, const char* mid_shot = nullptr) {
  std::vector<int> tops;
  for (int t = 0; t < ticks; ++t) {
    tick();
    const auto frame = capture(cat);
    if (mid_shot && t == 2) snapshot(frame, mid_shot);
    tops.push_back(lit_rows(frame, below, 320).first);
  }
  return tops;
}

class Listener : public game::CompanionRoom {
 public:
  using CompanionRoom::CompanionRoom;
  std::vector<std::string> lines;

 private:
  void dialogue(const engine::ScriptSpeaker*, const char*, const char* text) override { lines.emplace_back(text); }
};

// 17 volte giù di fila, poi si chiude quello che il gatto stava dicendo: l'easter egg parte dopo.
void press_for_egg(game::CompanionRoom& cat) {
  for (int i = 0; i < game::CompanionRoom::kEggPresses; ++i) tick(platform::BTN_DOWN);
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

void test_companion_dialogues_use_paws_and_hearts() {
  World w;
  wait_ticks(60);
  TEST_ASSERT_TRUE(w.companion.run("companion_line_3"));
  tick();
  tick(platform::BTN_B);
  TEST_ASSERT_TRUE(w.companion.dialog().is_open());
  snapshot(w.companion, "companion_dialogue_paws");
  const auto cat = capture(w.companion);
  w.companion.dialog().close();
  TEST_ASSERT_TRUE(w.companion.run("companion_kiss"));
  for (int t = 0; t < 30 && !w.companion.dialog().is_open(); ++t) tick();
  tick(platform::BTN_B);
  TEST_ASSERT_TRUE(w.companion.dialog().is_open());
  snapshot(w.companion, "companion_dialogue_kiss");
  const auto kiss = capture(w.companion);
  int changed = 0;
  for (int y = engine::DialogBox::kBottomY; y < engine::DialogBox::kBottomY + 8; ++y) {
    for (int x = 12; x < 468; ++x) changed += cat[y * 480 + x] != kiss[y * 480 + x];
  }
  TEST_ASSERT_GREATER_THAN(100, changed);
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

// Il menu del companion non ha CHIUDI: lo chiude B, senza scegliere niente e senza carezze.
void test_b_closes_the_menu_without_choosing() {
  World w;
  wait_ticks(60);
  const int pets_before = pets(w.state);
  tick(platform::BTN_MENU);
  for (int t = 0; t < 300 && !w.companion.choice_menu().is_open(); ++t) {
    tick(w.companion.dialog().is_open() && w.companion.dialog().page_complete() ? platform::BTN_A : 0);
  }
  TEST_ASSERT_TRUE(w.companion.choice_menu().is_open());
  snapshot(w.companion, "companion_menu");
  tick(platform::BTN_DOWN);
  tick(platform::BTN_B);
  TEST_ASSERT_FALSE(w.companion.choice_menu().is_open());
  TEST_ASSERT_FALSE(w.companion.script_running());
  TEST_ASSERT_FALSE(w.companion.dialog().is_open());
  wait_ticks(30);
  TEST_ASSERT_FALSE(w.companion.dialog().is_open());
  TEST_ASSERT_FALSE(w.companion.choice_menu().is_open());
  TEST_ASSERT_EQUAL(pets_before, pets(w.state));
  tick(platform::BTN_MENU);
  for (int t = 0; t < 300 && !w.companion.choice_menu().is_open(); ++t) {
    tick(w.companion.dialog().is_open() && w.companion.dialog().page_complete() ? platform::BTN_A : 0);
  }
  TEST_ASSERT_TRUE(w.companion.choice_menu().is_open());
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

void test_deep_sleep_from_the_cat_menu_asks_first() {
  World w;
  wait_ticks(60);
  const int asleep_before = platform::fake::deep_sleeps();
  const int no = 0, sleep = 1;
  w.companion.run("companion_sleep");
  play(w.companion, &no, 1);
  TEST_ASSERT_EQUAL(asleep_before, platform::fake::deep_sleeps());
  w.companion.run("companion_sleep");
  play(w.companion, &sleep, 1);
  TEST_ASSERT_EQUAL(asleep_before + 1, platform::fake::deep_sleeps());
}

// Ogni mazzo entra nel limite: una battuta oltre kMaxDeck non uscirebbe mai.
void test_every_deck_fits_the_limit() {
  for (const char* prefix : {"companion_line_", "companion_egg_", "companion_dizzy_", "companion_grumpy_",
                             "companion_pet_"}) {
    int count = 0;
    for (std::size_t i = 0; i < gen::story::kLabelCount; ++i) {
      const char* name = gen::story::kLabels[i].name;
      // companion_pet_ non deve prendere companion_pets_: dopo il prefisso viene subito il numero.
      if (std::strncmp(name, prefix, std::strlen(prefix)) == 0 && std::isdigit(name[std::strlen(prefix)])) ++count;
    }
    TEST_ASSERT_GREATER_THAN_MESSAGE(0, count, prefix);
    TEST_ASSERT_LESS_OR_EQUAL_MESSAGE(game::CompanionRoom::kMaxDeck, count, prefix);
  }
}

// Ogni chiacchiera si chiude da sola: le battute semplici e quelle con una domanda, qualunque risposta.
void test_every_chatter_line_finishes() {
  for (std::size_t i = 0; i < gen::story::kLabelCount; ++i) {
    const char* name = gen::story::kLabels[i].name;
    if (std::strncmp(name, "companion_line_", 15) != 0) continue;
    for (int answer : {0, 1}) {
      World w;
      wait_ticks(60);
      TEST_ASSERT_TRUE_MESSAGE(w.companion.run(name), name);
      int t = 0;
      for (; t < 30 * 60 && (w.companion.script_running() || w.companion.dialog().is_open()); ++t) {
        if (w.companion.choice_menu().is_open()) {
          tick(answer ? platform::BTN_DOWN | platform::BTN_RIGHT : 0);
          tick(platform::BTN_A);
        } else {
          tick(w.companion.dialog().is_open() && w.companion.dialog().page_complete() ? platform::BTN_A : 0);
        }
      }
      TEST_ASSERT_LESS_THAN_MESSAGE(30 * 60, t, name);
    }
  }
}

// Nel prologo il gatto ha lo stesso muso del companion: occhi grandi, pupilla con i riflessi, naso.
void test_prologue_shows_the_companion_face() {
  engine::GameState state;
  game::StoryRoom story(scenes, state, synth);
  story.start_in("VOID", "center");
  scenes.start(&story);
  TEST_ASSERT_TRUE(story.run("boot"));
  // La prima battuta del gatto ("Oh."), con gli occhi già aperti.
  for (int t = 0; t < 600 && !(story.dialog().is_open() && story.dialog().frame() == engine::DialogBox::Frame::Cat);
       ++t) {
    tick(story.dialog().is_open() && story.dialog().page_complete() ? platform::BTN_A : 0);
  }
  TEST_ASSERT_TRUE(story.dialog().is_open());
  const harness::Frame shown = harness::capture(story);
  const harness::Frame face = harness::capture([](engine::Canvas& canvas) {
    canvas.fill(0);
    game::cat_face::draw(canvas, game::cat_face::kAboveBottomBox, game::cat_face::Look());
  });
  snapshot(shown, "prologue_face");
  const int top = game::cat_face::kAboveBottomBox + game::cat_face::kTop;
  const int bottom = game::cat_face::kAboveBottomBox + game::cat_face::kBottom;
  int differences = 0, ink = 0;
  for (int y = top; y < bottom; ++y) {
    for (int x = 0; x < engine::Canvas::kWidth; ++x) {
      differences += shown[y * engine::Canvas::kWidth + x] != face[y * engine::Canvas::kWidth + x];
      ink += face[y * engine::Canvas::kWidth + x] != 0;
    }
  }
  TEST_ASSERT_GREATER_THAN(20000, ink);
  TEST_ASSERT_EQUAL(0, differences);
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
  TEST_ASSERT_TRUE(w.story.run("finale"));
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(w.story, nullptr, 0));
  wait_ticks(30);
  TEST_ASSERT_EQUAL_PTR(&w.companion, scenes.current());
  TEST_ASSERT_EQUAL(0, face_rim_pixels(capture(w.story)));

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

void test_tapping_the_eyes_acts_like_a() {
  World w;
  wait_ticks(60);
  TEST_ASSERT_EQUAL(static_cast<int>(Mood::Idle), static_cast<int>(w.companion.mood()));
  tap(kLeftEyeX, kEyesY);
  TEST_ASSERT_EQUAL(static_cast<int>(Mood::Curious), static_cast<int>(w.companion.mood()));
  TEST_ASSERT_TRUE(w.companion.script_running());
  TEST_ASSERT_EQUAL(0, pets(w.state));
}

void test_a_tap_waits_for_release_before_starting_a_dialogue() {
  World w;
  wait_ticks(60);
  hold_finger(20, 300, 1, false);
  TEST_ASSERT_FALSE(w.companion.script_running());
  fake::set_touch(false);
  wait_ticks(3);
  TEST_ASSERT_TRUE(w.companion.script_running());
}

void test_touch_wakes_without_starting_a_dialogue() {
  World w;
  wait_ticks(static_cast<int>(game::CompanionRoom::kAsleepAfter) + 30 * 10);
  TEST_ASSERT_EQUAL(static_cast<int>(Mood::Asleep), static_cast<int>(w.companion.mood()));
  tap(320, 120);
  TEST_ASSERT_EQUAL(static_cast<int>(Mood::Startled), static_cast<int>(w.companion.mood()));
  TEST_ASSERT_FALSE(w.companion.script_running());
  wait_ticks(60);
  TEST_ASSERT_EQUAL(static_cast<int>(Mood::Idle), static_cast<int>(w.companion.mood()));
}

void test_a_held_finger_does_not_confirm_a_choice() {
  World w;
  wait_ticks(60);
  tick(platform::BTN_MENU);
  tick();
  TEST_ASSERT_TRUE(w.companion.dialog().is_open());
  for (int i = 0; i < 30 && !w.companion.choice_menu().is_open(); ++i) tick(i % 2 ? 0 : platform::BTN_A);
  TEST_ASSERT_TRUE(w.companion.choice_menu().is_open());
  hold_finger(kLeftEyeX, kEyesY, 20, false);
  fake::set_touch(false);
  wait_ticks(3);
  TEST_ASSERT_TRUE(w.companion.choice_menu().is_open());
  TEST_ASSERT_EQUAL(0, pets(w.state));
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

void test_a_short_tap_anywhere_says_something() {
  World w;
  wait_ticks(60);
  tap(20, 300);
  TEST_ASSERT_TRUE(w.companion.script_running());
  TEST_ASSERT_EQUAL(0, pets(w.state));
}

void test_tap_confirms_the_selected_choice_like_a() {
  World w;
  wait_ticks(60);
  TEST_ASSERT_TRUE(w.companion.run("companion_line_1"));
  for (int t = 0; t < 300 && !w.companion.choice_menu().is_open(); ++t) {
    tick(w.companion.dialog().is_open() && w.companion.dialog().page_complete() ? platform::BTN_A : platform::BTN_B);
  }
  TEST_ASSERT_TRUE(w.companion.choice_menu().is_open());
  tick(platform::BTN_RIGHT);
  TEST_ASSERT_EQUAL(1, w.companion.choice_menu().selected());
  tap(20, 300);
  TEST_ASSERT_FALSE(w.companion.choice_menu().is_open());
}

void test_easter_egg_dialogue_border_loops_until_a_closes_it() {
  World w;
  wait_ticks(60);
  press_for_egg(w.companion);
  for (int t = 0; t < game::CompanionRoom::kEggTicks + 5 && !w.companion.dialog().is_open(); ++t) tick();
  TEST_ASSERT_TRUE(w.companion.dialog().is_open());
  const auto border_color = [&]() {
    const auto pixels = capture(w.companion);
    const uint16_t pixel = pixels[engine::DialogBox::kBottomY * 480 + 76];
    return static_cast<uint16_t>((pixel >> 8) | (pixel << 8));
  };
  TEST_ASSERT_EQUAL_HEX16(0xFB20, border_color());
  tick(platform::BTN_B);
  wait_ticks(game::CompanionRoom::kEggTicks / 2 - 1);
  TEST_ASSERT_TRUE(w.companion.dialog().is_open());
  TEST_ASSERT_EQUAL_HEX16(0x9A5F, border_color());
  snapshot(w.companion, "egg_dialogue_purple");
  wait_ticks(game::CompanionRoom::kEggTicks / 2);
  TEST_ASSERT_EQUAL_HEX16(0xFB20, border_color());
  snapshot(w.companion, "egg_dialogue_orange");
  for (int t = 0; t < game::CompanionRoom::kEggTicks; ++t) {
    if (t % 3 == 0) {
      char shot[32];
      std::snprintf(shot, sizeof(shot), "egg_loop_%02d", t / 3);
      snapshot(w.companion, shot);
    }
    tick();
  }
  wait_ticks(game::CompanionRoom::kEggTicks / 2);
  TEST_ASSERT_EQUAL_HEX16(0x9A5F, border_color());
  TEST_ASSERT_TRUE(w.companion.dialog().page_complete());
  tick(platform::BTN_A);
  TEST_ASSERT_FALSE(w.companion.dialog().is_open());
  TEST_ASSERT_EQUAL_HEX16(0, border_color());
  snapshot(w.companion, "egg_dialogue_closed");

  TEST_ASSERT_TRUE(w.companion.run("companion_line_3"));
  tick();
  TEST_ASSERT_EQUAL_HEX16(0xFB20, border_color());
  wait_ticks(game::CompanionRoom::kEggTicks / 2);
  TEST_ASSERT_EQUAL_HEX16(0xFB20, border_color());
}

// 17 volte giù in fretta: gli occhi vanno sul viola e tornano, poi una frase strana. Piano non
// succede, e 17 A fanno solo parlare il gatto.
void test_seventeen_quick_down_presses_turn_the_eyes_purple() {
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
    tick(platform::BTN_DOWN);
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

// Il muso del finale è sfondo: Bia ci passa davanti, e un disegno mostrato lo sostituisce.
void test_finale_face_stays_behind_bia_and_gives_way_to_drawings() {
  World w;
  w.story.start_in("VOID", "center");
  scenes.start(&w.story);
  TEST_ASSERT_TRUE(w.story.run("finale"));
  bool bia_checked = false, drawing_checked = false;
  for (int t = 0; t < 30 * 120 && !drawing_checked; ++t) {
    const bool line = w.story.dialog().is_open() && w.story.dialog().page_complete();
    if (line && !bia_checked && w.story.dialog().frame() == engine::DialogBox::Frame::Bia) {
      engine::Actor* bia = w.story.find_actor("bia");
      TEST_ASSERT_NOT_NULL(bia);
      const int eye_x = engine::Canvas::kWidth / 2 - game::cat_face::kEyeGap / 2;
      const int eye_y = game::cat_face::kAboveBottomBox;
      bia->place(eye_x, eye_y + 24);
      const harness::Frame with = capture(w.story);
      bia->visible = false;
      const harness::Frame without = capture(w.story);
      bia->visible = true;
      TEST_ASSERT_GREATER_THAN(0, face_rim_pixels(without));
      int changed = 0;
      for (int y = eye_y - 24; y < eye_y + 24; ++y)
        for (int x = eye_x - 24; x < eye_x + 24; ++x)
          changed += with[y * engine::Canvas::kWidth + x] != without[y * engine::Canvas::kWidth + x];
      TEST_ASSERT_GREATER_THAN(0, changed);
      bia_checked = true;
    }
    if (line && bia_checked) {
      const harness::Frame frame = capture(w.story);
      int drawing = 0;
      for (int y = 40; y < 50; ++y)  // sopra gli occhi
        for (int x = 200; x < 352; ++x) drawing += frame[y * engine::Canvas::kWidth + x] != 0;  // Bia è più a sinistra
      if (drawing > 20) {
        TEST_ASSERT_EQUAL(0, face_rim_pixels(frame));
        drawing_checked = true;
      }
    }
    advance_story(w.story);
  }
  TEST_ASSERT_TRUE(bia_checked);
  TEST_ASSERT_TRUE(drawing_checked);
}

// Dopo il finale "TORNA NEL GIOCO" riporta Tommi a camminare, senza il muso del finale addosso.
void test_visit_after_the_finale_brings_back_tommi_without_the_face() {
  World w;
  w.story.set_companion(&w.companion);
  w.story.start_in("VOID", "center");
  scenes.start(&w.story);
  TEST_ASSERT_TRUE(w.story.run("finale"));
  for (int t = 0; t < 30 * 300 && scenes.current() != &w.companion; ++t) advance_story(w.story);
  TEST_ASSERT_TRUE(scenes.current() == &w.companion);
  wait_ticks(60);
  TEST_ASSERT_TRUE(w.companion.run("companion_visit"));
  play(w.companion, nullptr, 0);
  for (int i = 0; i < 40 && scenes.current() != &w.story; ++i) tick();
  TEST_ASSERT_TRUE(scenes.current() == &w.story);
  wait_ticks(30);
  TEST_ASSERT_TRUE(w.story.player().visible);
  TEST_ASSERT_EQUAL(0, face_rim_pixels(capture(w.story)));
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(w.story, nullptr, 0));
  const int x = w.story.player().x();
  for (int i = 0; i < 10; ++i) hold(platform::BTN_LEFT);
  hold(0);
  TEST_ASSERT_LESS_THAN(x, w.story.player().x());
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
  TEST_ASSERT_GREATER_THAN(pupil_center(left, false) + 20, pupil_center(right, false));
  hold_finger(240, 60, 20, true);
  const auto up = capture(w.companion);
  hold_finger(240, 220, 20, true);
  const auto down = capture(w.companion);
  TEST_ASSERT_GREATER_THAN(pupil_center(up, true) + 15, pupil_center(down, true));
}

void test_petting_and_spinning_are_exclusive_until_the_finger_is_lifted() {
  for (int sign : {-1, 1}) {
    input = engine::Input();
    fake::set_touch(false);
    World w;
    wait_ticks(60);
    int circle[40][2];
    for (int i = 0; i < 40; ++i) {
      const float angle = sign * i * 2 * 3.14159265f / 16;
      circle[i][0] = 240 + static_cast<int>(100 * std::cos(angle));
      circle[i][1] = kEyesY + static_cast<int>(80 * std::sin(angle));
    }
    drag(circle, 40);
    TEST_ASSERT_EQUAL(0, pets(w.state));
    TEST_ASSERT_EQUAL(static_cast<int>(Mood::Dizzy), static_cast<int>(w.companion.mood()));
    TEST_ASSERT_FALSE(w.companion.script_running());
  }

  input = engine::Input();
  fake::set_touch(false);
  World pet;
  wait_ticks(60);
  int points[110][2];
  for (int i = 0; i < 110; ++i) {
    if (i < 8) {
      points[i][0] = i % 2 ? 140 : 190;
      points[i][1] = kEyesY;
    } else {
      const float a = (i - 8) * 2 * 3.14159265f / 16;
      points[i][0] = 240 + static_cast<int>(100 * std::cos(a));
      points[i][1] = kEyesY + static_cast<int>(80 * std::sin(a));
    }
  }
  drag(points, 110);
  TEST_ASSERT_EQUAL(1, pets(pet.state));
  TEST_ASSERT_NOT_EQUAL(static_cast<int>(Mood::Dizzy), static_cast<int>(pet.companion.mood()));
  TEST_ASSERT_FALSE(pet.companion.script_running());
  wait_ticks(3);
  int circle[40][2];
  for (int i = 0; i < 40; ++i) {
    const float a = i * 2 * 3.14159265f / 16;
    circle[i][0] = 240 + static_cast<int>(100 * std::cos(a));
    circle[i][1] = kEyesY + static_cast<int>(80 * std::sin(a));
  }
  drag(circle, 40);
  TEST_ASSERT_EQUAL(1, pets(pet.state));
  TEST_ASSERT_EQUAL(static_cast<int>(Mood::Dizzy), static_cast<int>(pet.companion.mood()));
}

void test_long_hold_and_drag_release_do_not_act_as_a() {
  World w;
  wait_ticks(60);
  hold_finger(240, kEyesY, 30, true);
  fake::set_touch(false);
  wait_ticks(3);
  TEST_ASSERT_FALSE(w.companion.script_running());
  TEST_ASSERT_EQUAL(0, pets(w.state));
  const int drag_points[][2] = {{100, kEyesY}, {140, kEyesY}, {190, kEyesY}, {230, kEyesY}};
  drag(drag_points, 4);
  wait_ticks(3);
  TEST_ASSERT_FALSE(w.companion.script_running());
  TEST_ASSERT_EQUAL(0, pets(w.state));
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

// Frecce in tondo due volte, o il dito che gira due volte attorno al centro: occhi a spirale,
// poi gli gira la testa.
void test_spinning_makes_it_dizzy() {
  World w;
  wait_ticks(60);
  const uint8_t round[] = {platform::BTN_UP, platform::BTN_RIGHT, platform::BTN_DOWN, platform::BTN_LEFT};
  for (int i = 0; i < game::CompanionRoom::kSpinSteps; ++i) tick(round[i % 4]);
  TEST_ASSERT_EQUAL(static_cast<int>(Mood::Dizzy), static_cast<int>(w.companion.mood()));
  wait_ticks(20);
  snapshot(w.companion, "companion_dizzy");
  wait_ticks(game::CompanionRoom::kDizzyTicks);
  TEST_ASSERT_TRUE(w.companion.script_running());

  World finger;
  wait_ticks(60);
  int circle[40][2];
  for (int k = 0; k < 40; ++k) {
    const float a = k * 2 * 3.14159265f / 16;
    circle[k][0] = 240 + static_cast<int>(100 * std::cos(a));
    circle[k][1] = kEyesY + static_cast<int>(80 * std::sin(a));
  }
  drag(circle, 40);
  TEST_ASSERT_EQUAL(static_cast<int>(Mood::Dizzy), static_cast<int>(finger.companion.mood()));
  TEST_ASSERT_EQUAL_MESSAGE(0, pets(finger.state), "Un giro non deve essere contato anche come carezza");
}

// Il tap parla come A; toccarlo a raffica lo fa comunque imbronciare.
void test_too_many_taps_make_it_grumpy() {
  World w;
  wait_ticks(60);
  tap(kLeftEyeX, kEyesY);
  const Mood first = w.companion.mood();
  TEST_ASSERT_EQUAL(static_cast<int>(Mood::Curious), static_cast<int>(first));
  for (int i = 1; i < game::CompanionRoom::kGrumpyTaps; ++i) tap(kLeftEyeX, kEyesY);
  TEST_ASSERT_EQUAL(static_cast<int>(Mood::Grumpy), static_cast<int>(w.companion.mood()));
  TEST_ASSERT_TRUE(w.companion.script_running());
  snapshot(w.companion, "companion_grumpy");
}

// Senza riquadri il muso sta in mezzo allo schermo, grande, con gli occhi ben distanziati.
void test_face_is_centered_when_nothing_is_open() {
  World w;
  wait_ticks(60);
  TEST_ASSERT_EQUAL(static_cast<int>(Mood::Idle), static_cast<int>(w.companion.mood()));
  const auto frame = capture(w.companion);
  const Lit face = lit_rows(frame, 0, 320);
  TEST_ASSERT_INT_WITHIN(1, face.first, 319 - face.last);
  TEST_ASSERT_GREATER_OR_EQUAL(140, face.last - face.first + 1);
  int left = 480, right = -1;
  for (int y = face.first; y <= face.last; ++y) {
    for (int x = 0; x < 480; ++x) {
      if (frame[y * 480 + x] == 0) continue;
      left = x < left ? x : left;
      right = x > right ? x : right;
    }
  }
  TEST_ASSERT_INT_WITHIN(1, left, 479 - right);
  TEST_ASSERT_GREATER_OR_EQUAL(32, left);
  TEST_ASSERT_GREATER_OR_EQUAL(340, right - left + 1);
  // Tra i due occhi, all'altezza del centro, c'è nero per circa mezzo occhio.
  int gap = 0;
  for (int x = left; x <= right; ++x) gap += frame[kEyesY * 480 + x] == 0;
  TEST_ASSERT_INT_WITHIN(12, 66, gap);
}

// Quando parla il muso sale piano finché occhi e naso stanno tutti sopra il riquadro; quando
// il riquadro si chiude torna giù allo stesso modo.
void test_face_slides_above_an_open_dialogue_and_back() {
  constexpr int kBox = engine::DialogBox::kBottomY;
  World w;
  wait_ticks(60);
  const Lit idle = lit_rows(capture(w.companion), 0, 320);
  TEST_ASSERT_GREATER_THAN(kBox, idle.last);  // da fermo il naso scende dove andrebbe il riquadro

  TEST_ASSERT_TRUE(w.companion.run("companion_line_3"));
  for (int t = 0; t < 10 && !w.companion.dialog().is_open(); ++t) tick();
  TEST_ASSERT_TRUE(w.companion.dialog().is_open());
  const std::vector<int> up = face_tops(w.companion, 14, 0, "companion_slide_up");
  TEST_ASSERT_TRUE(w.companion.dialog().is_open());
  for (std::size_t t = 1; t < up.size(); ++t) TEST_ASSERT_LESS_OR_EQUAL(up[t - 1], up[t]);
  TEST_ASSERT_LESS_THAN(idle.first - 20, up.back());
  TEST_ASSERT_EQUAL(up.back(), up[10]);
  int moved = 0;
  for (std::size_t t = 1; t < up.size(); ++t) moved += up[t] != up[t - 1];
  TEST_ASSERT_GREATER_OR_EQUAL(5, moved);  // scivola, non salta
  const auto above = capture(w.companion);
  snapshot(above, "companion_dialogue_raised");
  expect_whole_face_in(above, idle, 0, kBox - 4, kBox - 4, kBox);

  for (int t = 0; t < 120 && !w.companion.dialog().page_complete(); ++t) tick(platform::BTN_B);
  tick(platform::BTN_A);
  TEST_ASSERT_FALSE(w.companion.dialog().is_open());
  const std::vector<int> down = face_tops(w.companion, 14, 0);
  for (std::size_t t = 1; t < down.size(); ++t) TEST_ASSERT_GREATER_OR_EQUAL(down[t - 1], down[t]);
  TEST_ASSERT_EQUAL(idle.first, down.back());
  TEST_ASSERT_EQUAL(down.back(), down[10]);
  const Lit back = lit_rows(capture(w.companion), 0, 320);
  TEST_ASSERT_EQUAL(idle.last, back.last);
  TEST_ASSERT_EQUAL(idle.count, back.count);
}

// Anche il menu, che è una scelta, fa salire il muso.
void test_face_rises_above_the_menu() {
  World w;
  wait_ticks(60);
  const Lit idle = lit_rows(capture(w.companion), 0, 320);
  tick(platform::BTN_MENU);
  for (int i = 0; i < 30 && !w.companion.choice_menu().is_open(); ++i) tick(i % 2 ? 0 : platform::BTN_A);
  TEST_ASSERT_TRUE(w.companion.choice_menu().is_open());
  wait_ticks(12);
  TEST_ASSERT_TRUE(w.companion.choice_menu().is_open());
  constexpr int kBox = engine::DialogBox::kBottomY;
  expect_whole_face_in(capture(w.companion), idle, 0, kBox - 4, kBox - 4, kBox);
}

// PARLA chiude il menu e la battuta parte con un altro script: il muso non deve abbassarsi nel mezzo.
void test_face_stays_up_from_menu_to_chatter() {
  World w;
  wait_ticks(60);
  tick(platform::BTN_MENU);
  for (int i = 0; i < 30 && !w.companion.choice_menu().is_open(); ++i) tick(i % 2 ? 0 : platform::BTN_A);
  TEST_ASSERT_TRUE(w.companion.choice_menu().is_open());
  wait_ticks(12);
  const int raised = lit_rows(capture(w.companion), 0, 320).first;
  tick(platform::BTN_A);  // PARLA è la prima voce
  const std::vector<int> tops = face_tops(w.companion, 14, 0);
  TEST_ASSERT_TRUE(w.companion.dialog().is_open());
  for (int top : tops) TEST_ASSERT_EQUAL(raised, top);
}

// Col riquadro in alto il muso scende invece di salire.
void test_face_slides_below_a_dialogue_on_top() {
  constexpr int kBoxEnd = engine::DialogBox::kTopY + engine::DialogBox::kHeight;
  World w;
  wait_ticks(60);
  const Lit idle = lit_rows(capture(w.companion), 0, 320);
  w.companion.player().place(240, 260);
  TEST_ASSERT_TRUE(w.companion.run("companion_line_3"));
  for (int t = 0; t < 10 && !w.companion.dialog().is_open(); ++t) tick();
  TEST_ASSERT_TRUE(w.companion.dialog().is_open());
  const std::vector<int> tops = face_tops(w.companion, 14, kBoxEnd);
  snapshot(w.companion, "companion_dialogue_on_top");
  for (std::size_t t = 1; t < tops.size(); ++t) TEST_ASSERT_GREATER_OR_EQUAL(tops[t - 1], tops[t]);
  expect_whole_face_in(capture(w.companion), idle, kBoxEnd + 4, 320, kBoxEnd, kBoxEnd + 4);
}

// La carezza vale dove si vedono gli occhi: fino al loro bordo basso, non sotto il naso.
void test_pet_area_follows_the_drawn_eyes() {
  World w;
  wait_ticks(60);
  const auto frame = capture(w.companion);
  int eye_bottom = -1;
  for (int y = 0; y < 320; ++y) {
    if (frame[y * 480 + kLeftEyeX] != 0) eye_bottom = y;
  }
  const Lit face = lit_rows(frame, 0, 320);
  TEST_ASSERT_GREATER_THAN(kEyesY + 50, eye_bottom);
  int low[24][2];
  for (int k = 0; k < 24; ++k) low[k][0] = k % 2 ? kLeftEyeX - 25 : kLeftEyeX + 25, low[k][1] = eye_bottom;
  drag(low, 24);
  TEST_ASSERT_EQUAL(1, pets(w.state));
  int high[24][2];
  for (int k = 0; k < 24; ++k) high[k][0] = k % 2 ? kLeftEyeX - 25 : kLeftEyeX + 25, high[k][1] = face.first;
  wait_ticks(60);
  play(w.companion, nullptr, 0);
  wait_ticks(12);
  drag(high, 24);
  TEST_ASSERT_EQUAL(2, pets(w.state));
  int below[24][2];
  for (int k = 0; k < 24; ++k) below[k][0] = k % 2 ? 215 : 265, below[k][1] = face.last + 40;
  wait_ticks(60);
  play(w.companion, nullptr, 0);
  wait_ticks(12);
  drag(below, 24);
  TEST_ASSERT_EQUAL(2, pets(w.state));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_starts_happy_then_idles);
  RUN_TEST(test_companion_dialogues_use_paws_and_hearts);
  RUN_TEST(test_kiss_from_the_menu);
  RUN_TEST(test_falls_asleep_and_wakes_up);
  RUN_TEST(test_idp_no_makes_it_rain);
  RUN_TEST(test_unanswered_choice_sleeps_and_wakes_without_selecting_an_answer);
  RUN_TEST(test_navigating_a_choice_counts_as_activity);
  RUN_TEST(test_b_closes_the_menu_without_choosing);
  RUN_TEST(test_talk_says_something);
  RUN_TEST(test_replay_keeps_name_and_unlock_and_starts_the_prologue);
  RUN_TEST(test_deep_sleep_from_the_cat_menu_asks_first);
  RUN_TEST(test_every_deck_fits_the_limit);
  RUN_TEST(test_every_chatter_line_finishes);
  RUN_TEST(test_prologue_shows_the_companion_face);
  RUN_TEST(test_replay_starts_in_the_same_darkness_as_the_first_prologue);
  RUN_TEST(test_audio_setting_is_saved_in_companion_and_preserved_by_replay);
  RUN_TEST(test_tapping_the_eyes_acts_like_a);
  RUN_TEST(test_a_tap_waits_for_release_before_starting_a_dialogue);
  RUN_TEST(test_touch_wakes_without_starting_a_dialogue);
  RUN_TEST(test_a_held_finger_does_not_confirm_a_choice);
  RUN_TEST(test_b_pets_and_counts_up_to_a_milestone);
  RUN_TEST(test_rubbing_the_eyes_with_a_finger_pets);
  RUN_TEST(test_eyes_follow_a_resting_finger);
  RUN_TEST(test_petting_and_spinning_are_exclusive_until_the_finger_is_lifted);
  RUN_TEST(test_long_hold_and_drag_release_do_not_act_as_a);
  RUN_TEST(test_spinning_makes_it_dizzy);
  RUN_TEST(test_too_many_taps_make_it_grumpy);
  RUN_TEST(test_a_makes_the_cat_say_something);
  RUN_TEST(test_a_short_tap_anywhere_says_something);
  RUN_TEST(test_tap_confirms_the_selected_choice_like_a);
  RUN_TEST(test_a_goes_through_every_line_before_repeating);
  RUN_TEST(test_easter_egg_dialogue_border_loops_until_a_closes_it);
  RUN_TEST(test_seventeen_quick_down_presses_turn_the_eyes_purple);
  RUN_TEST(test_visit_the_game_and_come_back_through_the_door);
  RUN_TEST(test_finale_face_stays_behind_bia_and_gives_way_to_drawings);
  RUN_TEST(test_visit_after_the_finale_brings_back_tommi_without_the_face);
  RUN_TEST(test_left_alone_it_keeps_busy_before_sleeping);
  RUN_TEST(test_easter_egg_lines_do_not_repeat_until_all_are_said);
  RUN_TEST(test_on_the_charger_it_never_sleeps);
  RUN_TEST(test_face_is_centered_when_nothing_is_open);
  RUN_TEST(test_face_slides_above_an_open_dialogue_and_back);
  RUN_TEST(test_face_stays_up_from_menu_to_chatter);
  RUN_TEST(test_face_rises_above_the_menu);
  RUN_TEST(test_face_slides_below_a_dialogue_on_top);
  RUN_TEST(test_pet_area_follows_the_drawn_eyes);
  return UNITY_END();
}
