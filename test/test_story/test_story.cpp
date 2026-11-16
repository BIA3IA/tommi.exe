#include <unity.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "engine/save.h"
#include "game/birthday_scene.h"
#include "game/name_entry_scene.h"
#include "generated/audio.h"
#include "../support/audio_preview.h"
#include "../support/story_harness.h"

using namespace harness;

void setUp() {
  input = engine::Input();
  fake::set_touch(false);
}
void tearDown() {}

void test_boot_the_second_no_reaches_the_hub() {
  engine::GameState state;
  game::StoryRoom room(scenes, state, synth);
  room.start_in("VOID", "center");
  scenes.start(&room);
  TEST_ASSERT_TRUE(room.run("boot"));

  const int no = 1;
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, &no, 1, "boot"));
  TEST_ASSERT_EQUAL_STRING("HUB", room.room()->name);
  TEST_ASSERT_TRUE(room.player().visible);
  snapshot(room, "boot_hub");
}

void test_boot_the_other_no_also_reaches_the_hub() {
  engine::GameState state;
  game::StoryRoom room(scenes, state, synth);
  room.start_in("VOID", "center");
  scenes.start(&room);
  room.run("boot");
  const int first_no = 0;
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, &first_no, 1));
  TEST_ASSERT_EQUAL_STRING("HUB", room.room()->name);
}

void test_bia_kiss_can_be_postponed_and_accepted_later() {
  engine::GameState state;
  game::StoryRoom room(scenes, state, synth);
  room.start_in("HUB", "start");
  scenes.start(&room);

  const int not_now = 1;
  room.run("bia_hub");
  play(room, &not_now, 1);
  TEST_ASSERT_EQUAL(1, flag(state, "bia_met"));
  TEST_ASSERT_EQUAL(0, flag(state, "kiss_1"));

  const int yes = 0;
  room.run("bia_hub");
  play(room, &yes, 1, "bia");
  TEST_ASSERT_EQUAL(1, flag(state, "kiss_1"));
}

void test_dialogue_letters_make_the_speaker_blip() {
  engine::GameState state;
  game::StoryRoom room(scenes, state, synth);
  room.start_in("HUB", "start");
  scenes.start(&room);
  tick();
  // Senza il tema dell'HUB e i suoni dei test prima, resta solo la voce del dialogo.
  TEST_ASSERT_TRUE(synth.stop_all());
  uint8_t samples[512];
  synth.fill(samples, sizeof(samples));
  synth.fill(samples, sizeof(samples));
  for (uint8_t v : samples) TEST_ASSERT_EQUAL_UINT8(128, v);

  room.run("hub_door");
  bool heard = false;
  for (int t = 0; t < 30 && !heard; ++t) {
    tick();
    synth.fill(samples, sizeof(samples));
    for (uint8_t v : samples) heard |= v != 128;
  }
  TEST_ASSERT_TRUE_MESSAGE(heard, "le lettere del dialogo non hanno prodotto suono");
}

void test_chapter_one_from_boot_to_the_first_interlude() {
  fake::clear_save();
  engine::GameState state;
  game::StoryRoom room(scenes, state, synth);
  room.start_in("VOID", "center");
  scenes.start(&room);

  room.run("boot");
  const int boot[] = {1, 2};  // l'altro "no", poi WAIT WYM
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, boot, 2));
  TEST_ASSERT_EQUAL_STRING("HUB", room.room()->name);
  tick();  // finito il prologo, al primo passo libero scatta il trigger d'arrivo
  play(room, nullptr, 0);
  TEST_ASSERT_EQUAL(1, flag(state, "seen_hub_arrival"));

  room.start_in("LIBRARY", "from_hub");
  tick();
  play(room, nullptr, 0);
  TEST_ASSERT_EQUAL(1, flag(state, "seen_library_arrival"));

  const int wrong[] = {0, 1};  // il Custode, "mancava la corrente"
  room.run("library_accuse");
  play(room, wrong, 2);
  room.run("library_accuse");
  play(room, wrong, 2);
  TEST_ASSERT_EQUAL(2, counter(state, "library_errors"));
  const int help_then_b[] = {3, 1, 1};  // dopo 2 errori l'aiuto di Bia, poi l'Orologiaia e il motivo
  room.run("library_accuse");
  play(room, help_then_b, 3, "library_accuse");
  TEST_ASSERT_EQUAL(0, flag(state, "memory_1"));
  const int shelf[] = {0, 0, 1, 0, 2, 4, 0, 3, 4};  // scambi 1-2, 3-5 e 4-5
  room.run("library_name_shelf");
  play(room, shelf, 9);
  TEST_ASSERT_EQUAL(1, flag(state, "memory_1"));

  room.start_in("HUB", "from_library");
  tick();
  play(room, nullptr, 0);
  TEST_ASSERT_EQUAL(1, flag(state, "seen_hub_return_1"));
  snapshot(room, "chapter_one_end");

  engine::GameState restarted;
  engine::SavePoint where;
  TEST_ASSERT_TRUE(engine::load_game(restarted, where));
  TEST_ASSERT_EQUAL(1, flag(restarted, "memory_1"));
  TEST_ASSERT_EQUAL_STRING("HUB", where.room);
}

void test_finale_names_the_cat_and_unlocks_the_companion() {
  fake::clear_save();
  engine::GameState state;
  game::StoryRoom room(scenes, state, synth);
  game::NameEntryScene name_entry(scenes, state, synth);
  game::BirthdayScene birthday(scenes);
  room.set_side_scenes(&name_entry, &birthday);
  room.start_in("HUB", "start");
  scenes.start(&room);
  for (const char* f : {"memory_1", "memory_2", "memory_3", "kiss_1", "kiss_2", "kiss_3", "seen_hub_arrival"}) {
    for (std::size_t i = 0; i < gen::story::kFlagCount; ++i) {
      if (std::strcmp(gen::story::kFlagNames[i].name, f) == 0) state.flags[gen::story::kFlagNames[i].id] = true;
    }
  }

  // Risposte: WTF, poi NON ANCORA, poi SÌ, poi CONFERMA.
  const int answers[] = {2, 1, 0, 0};
  int answered = 0;
  bool typed = false;
  bool saw_birthday = false;
  room.run("finale");
  for (int t = 0; t < 30 * 600 && room.script_running(); ++t) {
    if (scenes.current() == &name_entry && !scenes.transitioning()) {
      if (!typed) {
        snapshot(name_entry, "name_entry");
        tick(platform::BTN_A);  // il cursore parte da "A"
        tick();
        for (int i = 0; i < 5; ++i) { tick(platform::BTN_DOWN); tick(); }
        for (int i = 0; i < 2; ++i) { tick(platform::BTN_RIGHT); tick(); }
        typed = true;
      }
      tick(platform::BTN_A);  // FATTO
      tick();
    } else if (scenes.current() == &birthday && !scenes.transitioning()) {
      if (!saw_birthday) snapshot(birthday, "birthday");
      saw_birthday = true;
      tick(platform::BTN_A);
      tick();
    } else if (room.choice_menu().is_open()) {
      const int target = answered < 4 ? answers[answered] : 0;
      for (int i = 0; i < 4; ++i) tick(platform::BTN_LEFT | platform::BTN_UP);
      for (int i = 0; i < target; ++i) { tick(platform::BTN_RIGHT | platform::BTN_DOWN); tick(); }
      tick(platform::BTN_A);
      ++answered;
    } else if (room.dialog().is_open()) {
      tick(room.dialog().page_complete() ? platform::BTN_A : platform::BTN_B);
    } else {
      tick();
    }
  }
  TEST_ASSERT_FALSE(room.script_running());
  TEST_ASSERT_TRUE(typed);
  TEST_ASSERT_TRUE(saw_birthday);
  TEST_ASSERT_EQUAL_STRING("A", state.cat_name);
  TEST_ASSERT_EQUAL(1, flag(state, "companion_unlocked"));
  TEST_ASSERT_EQUAL(1, flag(state, "story_completed"));

  engine::GameState restarted;
  engine::SavePoint where;
  TEST_ASSERT_TRUE(engine::load_game(restarted, where));
  TEST_ASSERT_EQUAL_STRING("A", restarted.cat_name);
  TEST_ASSERT_EQUAL(1, flag(restarted, "companion_unlocked"));
  TEST_ASSERT_EQUAL_STRING("HUB", where.room);  // il buio del finale non diventa il punto di ripartenza
}

void test_name_normalization() {
  char a[16] = "  Pixel  ";
  TEST_ASSERT_TRUE(game::NameEntryScene::normalize(a));
  TEST_ASSERT_EQUAL_STRING("Pixel", a);
  char b[16] = "   ";
  TEST_ASSERT_FALSE(game::NameEntryScene::normalize(b));
  char c[16] = "Gatto Nero";
  TEST_ASSERT_TRUE(game::NameEntryScene::normalize(c));
  TEST_ASSERT_EQUAL_STRING("Gatto Nero", c);
}

namespace {

struct Blank : engine::Scene {
  void update(const engine::Input&) override {}
  void draw(engine::Canvas&) override {}
};

// La tastiera aperta e pronta a ricevere input, con `start` già scritto.
struct Keyboard {
  engine::GameState state;
  Blank back;
  game::NameEntryScene scene{scenes, state, synth};

  explicit Keyboard(const char* start) {
    std::strcpy(state.cat_name, start);
    scenes.start(&back);
    scene.open(&back);
    for (int i = 0; i < 40 && scenes.transitioning(); ++i) tick();
    TEST_ASSERT_TRUE(scenes.current() == &scene);
  }
};

// Centro del tasto in riga/colonna, con la geometria della tastiera disegnata (tasti 28 px, passo 32).
void tap_key(int row, int col, int width = 1) { tap(18 + col * 32 + (width * 32 - 4) / 2, 118 + row * 32 + 14); }

constexpr int kSpecialRow = 5;
void tap_space() { tap_key(kSpecialRow, 0, 4); }
void tap_delete() { tap_key(kSpecialRow, 5, 4); }
void tap_done() { tap_key(kSpecialRow, 10, 4); }

}  // namespace

void test_name_entry_stylus_types_and_confirms() {
  Keyboard k("");
  tap_key(1, 1);  // P
  tap_key(2, 8);  // i
  tap_key(3, 9);  // x
  tap_space();
  tap_key(4, 7);  // 7
  tap_done();
  TEST_ASSERT_TRUE(k.scene.finished());
  TEST_ASSERT_EQUAL_STRING("Pix 7", k.state.cat_name);
}

void test_name_entry_stylus_deletes_and_moves_the_cursor() {
  Keyboard k("Ab");
  tap_delete();
  tap_key(0, 1);  // B: il cursore resta lì, A lo ripete
  tick(platform::BTN_A);
  tick();
  tap_done();
  TEST_ASSERT_TRUE(k.scene.finished());
  TEST_ASSERT_EQUAL_STRING("ABB", k.state.cat_name);
}

void test_name_entry_stylus_ignores_taps_outside_the_keys() {
  Keyboard k("");
  tap(47, 132);   // tra A e B
  tap(240, 20);   // titolo
  tap(240, 76);   // campo del nome
  tap(470, 292);  // a destra di FATTO
  // Niente scritto e cursore fermo su A.
  tick(platform::BTN_A);
  tick();
  tap_done();
  TEST_ASSERT_TRUE(k.scene.finished());
  TEST_ASSERT_EQUAL_STRING("A", k.state.cat_name);
}

void test_name_entry_stylus_rejects_a_blank_name() {
  Keyboard k("");
  tap_space();
  tap_done();
  TEST_ASSERT_FALSE(k.scene.finished());
  TEST_ASSERT_TRUE(scenes.current() == &k.scene);
}

// Una frase ripetuta, identica per tutte le voci, con pause e cadenza controllate.
void test_dump_voice_samples() {
  const char* dir = std::getenv("TOMMI_FRAMES");
  if (!dir) TEST_IGNORE_MESSAGE("TOMMI_FRAMES non impostata");
  for (std::size_t i = 0; i < gen::audio::kVoiceCount; ++i) {
    const auto& named = gen::audio::kVoices[i];
    engine::Synth synth(12345);
    std::vector<uint8_t> audio;
    // Stesso testo, un carattere per tick a 30 Hz; spazi e punteggiatura restano muti.
    const char* phrase = "Ti aspettavo qui. Facciamo ancora due passi, poi torniamo a casa. ";
    unsigned letters = 0;
    unsigned tick = 0;
    for (int repeat = 0; repeat < 3; ++repeat) {
      for (const char* c = phrase; *c; ++c) {
        if ((*c >= 'a' && *c <= 'z') || (*c >= 'A' && *c <= 'Z')) {
          if (letters++ % named.voice->every == 0) TEST_ASSERT_TRUE(synth.blip(*named.voice));
        }
        const unsigned frames = (*c == '.' || *c == ',') ? 8 : 1;
        const auto start = tick * engine::Synth::kSampleRate / 30;
        tick += frames;
        audio_preview::append(synth, audio, tick * engine::Synth::kSampleRate / 30 - start);
      }
    }
    audio_preview::append(synth, audio, engine::Synth::kSampleRate / 2);
    audio_preview::write(dir, std::string("voce_") + named.name, audio);
  }
}

// Il campo del nome ha il bordo del gatto e le sue zampe ai lati; il testo resta dentro.
void test_name_entry_field_wears_the_cat_frame() {
  Keyboard k("WWWWWWWWWW");
  const Frame pixels = capture(k.scene);
  snapshot(pixels, "name_entry_framed");
  int orange = 0, paws = 0;
  for (int y = 52; y < 100; ++y) {
    for (int x = 0; x < 480; ++x) {
      const uint16_t c = static_cast<uint16_t>((pixels[y * 480 + x] >> 8) | (pixels[y * 480 + x] << 8));
      const bool field = x >= 120 && x < 360;
      const bool inside = x >= 126 && x < 354 && y >= 58 && y < 94;
      if (c == 0xFFFF) TEST_ASSERT_TRUE_MESSAGE(inside, "bianco fuori dall'area del testo");
      if (field && !inside) orange += c == engine::DialogBox::kCatOrange;
      if (!field) paws += c == engine::DialogBox::kCatOrange;
    }
  }
  TEST_ASSERT_GREATER_THAN(400, orange);
  TEST_ASSERT_GREATER_THAN(300, paws);
}

// Un comando che non aspetta, subito dopo una scena laterale, non deve ereditarne l'attesa.
void test_commands_after_a_side_scene_do_not_wait_for_it() {
  engine::GameState state;
  game::StoryRoom room(scenes, state, synth);
  game::NameEntryScene name_entry(scenes, state, synth);
  game::BirthdayScene birthday(scenes);
  room.set_side_scenes(&name_entry, &birthday);
  room.start_in("HUB", "start");
  scenes.start(&room);
  // ScriptHost è una base privata: il cast in stile C è l'unico modo di parlarle come fa la VM.
  auto& host = (engine::ScriptHost&)room;

  host.special("name_entry");
  TEST_ASSERT_FALSE(host.action_done());
  host.special("cat_heart");
  TEST_ASSERT_TRUE(host.action_done());

  host.special("name_entry");
  host.move_to("bia", "start");
  TEST_ASSERT_TRUE(host.action_done());

  host.special("name_entry");
  host.move_by("bia", 4, 0);
  TEST_ASSERT_TRUE(host.action_done());
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_boot_the_second_no_reaches_the_hub);
  RUN_TEST(test_boot_the_other_no_also_reaches_the_hub);
  RUN_TEST(test_bia_kiss_can_be_postponed_and_accepted_later);
  RUN_TEST(test_dialogue_letters_make_the_speaker_blip);
  RUN_TEST(test_chapter_one_from_boot_to_the_first_interlude);
  RUN_TEST(test_finale_names_the_cat_and_unlocks_the_companion);
  RUN_TEST(test_commands_after_a_side_scene_do_not_wait_for_it);
  RUN_TEST(test_name_normalization);
  RUN_TEST(test_name_entry_stylus_types_and_confirms);
  RUN_TEST(test_name_entry_stylus_deletes_and_moves_the_cursor);
  RUN_TEST(test_name_entry_stylus_ignores_taps_outside_the_keys);
  RUN_TEST(test_name_entry_stylus_rejects_a_blank_name);
  RUN_TEST(test_name_entry_field_wears_the_cat_frame);
  RUN_TEST(test_dump_voice_samples);
  return UNITY_END();
}
