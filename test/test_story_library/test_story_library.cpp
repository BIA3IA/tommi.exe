#include <unity.h>

#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include "../support/story_harness.h"
#include "engine/script_vm.h"

using namespace harness;

namespace {

void set(engine::GameState& state, const char* name, int value = 1) {
  for (std::size_t i = 0; i < gen::story::kFlagCount; ++i) {
    if (std::strcmp(gen::story::kFlagNames[i].name, name) == 0) {
      state.flags[gen::story::kFlagNames[i].id] = value;
      return;
    }
  }
  for (std::size_t i = 0; i < gen::story::kCounterCount; ++i) {
    if (std::strcmp(gen::story::kCounterNames[i].name, name) == 0) {
      state.counters[gen::story::kCounterNames[i].id] = value;
      return;
    }
  }
  TEST_FAIL_MESSAGE(name);
}

// Legge uno script senza stanza né grafica: tiene il testo delle battute e dei menu,
// così si può controllare *quale* aiuto o quale seconda lettura compare.
class Reader : public engine::ScriptHost {
 public:
  std::vector<std::string> lines;
  std::vector<std::string> menus;  // opzioni visibili di ogni scelta, separate da '|'

  Reader(engine::GameState& state, const char* label, std::vector<int> answers = {})
      : answers_(std::move(answers)), vm_(engine::ScriptProgram::generated(), state, *this) {
    TEST_ASSERT_TRUE_MESSAGE(vm_.start(label), label);
    for (int t = 0; t < 1000 && vm_.running(); ++t) vm_.tick();
    TEST_ASSERT_FALSE_MESSAGE(vm_.running(), "lo script non finisce");
    TEST_ASSERT_EQUAL_MESSAGE(answers_.size(), answered_, "risposte non usate");
  }

  bool said(const char* text) const {
    for (const auto& line : lines) {
      if (line.find(text) != std::string::npos) return true;
    }
    return false;
  }

  void dialogue(const engine::ScriptSpeaker*, const char*, const char* text) override { lines.emplace_back(text); }
  void choice(const engine::ScriptChoice* options, uint16_t count) override {
    std::string menu;
    for (uint16_t i = 0; i < count; ++i) menu += std::string(i ? "|" : "") + options[i].text;
    menus.push_back(menu);
    TEST_ASSERT_LESS_THAN_MESSAGE(answers_.size(), answered_, ("scelta senza risposta: " + menu).c_str());
    const int answer = answers_[answered_++];
    TEST_ASSERT_LESS_THAN_MESSAGE(count, answer, ("opzione inesistente in: " + menu).c_str());
    result_ = options[answer].original_index;
  }
  void wait(uint16_t) override {}
  void fade(bool) override {}
  void room(const char*, const char*) override {}
  void move_to(const char*, const char*) override {}
  void move_by(const char*, int16_t, int16_t) override {}
  void face(const char*, uint16_t) override {}
  void show_actor(const char*) override {}
  void hide_actor(const char*) override {}
  void show_image(const char*, int16_t, int16_t) override {}
  void hide_image() override {}
  void music(const char*) override {}
  void sfx(const char*) override {}
  void led(uint8_t, uint8_t, uint8_t) override {}
  void give(const char*, const char*, const char*) override {}
  void checkpoint() override {}
  void special(const char*) override {}
  bool action_done() const override { return true; }
  uint16_t choice_result() const override { return result_; }
  void error(const char* message, uint16_t) override { TEST_FAIL_MESSAGE(message); }

 private:
  std::vector<int> answers_;
  std::size_t answered_ = 0;
  uint16_t result_ = 0;
  engine::ScriptVM vm_;
};

void enter(game::StoryRoom& room) {
  room.start_in("LIBRARY", "from_hub");
  scenes.start(&room);
}

void hold(uint8_t buttons) {
  fake::set_buttons(buttons);
  for (int ms = 0; ms < 33; ++ms) input.poll(++now);
  input.update();
  scenes.update(input);
}

// Menu del Bibliotecario: SO CHI MENTE. / I NOMI? / ALTRO… / CIAO
constexpr int kAccuse = 0, kA = 0, kB = 1, kC = 2, kHelp = 3;

}  // namespace

void setUp() {
  input = engine::Input();
  fake::set_buttons(0);
}
void tearDown() {}

void test_arrival_plays_when_entering_and_only_once() {
  engine::GameState state;
  game::StoryRoom room(scenes, state, synth);
  enter(room);
  tick();
  TEST_ASSERT_TRUE_MESSAGE(room.script_running(), "il trigger d'arrivo non è scattato");
  for (int t = 0; t < 40; ++t) tick();
  snapshot(room, "library_arrival");
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, nullptr, 0));
  TEST_ASSERT_EQUAL(1, flag(state, "seen_library_arrival"));
  snapshot(room, "library_room");

  Reader again(state, "library_arrival");
  TEST_ASSERT_EQUAL(0, again.lines.size());
}

void test_librarian_before_the_arrival_plays_it_first() {
  engine::GameState state;
  Reader talk(state, "library_librarian");
  TEST_ASSERT_TRUE(talk.said("SHHHH."));
  TEST_ASSERT_TRUE(talk.said("Trovate la dichiarazione falsa e il registro è vostro."));
  TEST_ASSERT_EQUAL(0, talk.menus.size());
  TEST_ASSERT_EQUAL(1, flag(state, "seen_library_arrival"));
}

void test_wrong_answers_count_and_help_appears_after_two() {
  engine::GameState state;
  set(state, "seen_library_arrival");

  Reader first(state, "library_librarian", {kAccuse, kA});
  TEST_ASSERT_EQUAL_STRING("A: IL CUSTODE|B: L'OROLOGIAIA|C: IL BIBLIOTECARIO", first.menus[1].c_str());
  TEST_ASSERT_TRUE(first.said("Rileggi la nota tecnica."));
  TEST_ASSERT_EQUAL(1, counter(state, "library_errors"));

  Reader second(state, "library_librarian", {kAccuse, kC});
  TEST_ASSERT_EQUAL(2, counter(state, "library_errors"));
  TEST_ASSERT_EQUAL(0, flag(state, "memory_1"));

  // Con 2 errori l'aiuto compare: primo livello, poi il secondo se lo si chiede ancora.
  Reader third(state, "library_librarian", {kAccuse, kHelp, kHelp, kA});
  TEST_ASSERT_EQUAL_STRING("A: IL CUSTODE|B: L'OROLOGIAIA|C: IL BIBLIOTECARIO|CHIEDI AIUTO A BIA",
                           third.menus[1].c_str());
  TEST_ASSERT_TRUE(third.said("Boh... io guarderei gli orari."));
  TEST_ASSERT_TRUE(third.said("cosa non torna alle 09:12?"));
  TEST_ASSERT_EQUAL(3, counter(state, "library_errors"));

  // Il primo aiuto è già stato dato: tornando a chiedere arriva subito il secondo.
  Reader fourth(state, "library_librarian", {kAccuse, kHelp, kC});
  TEST_ASSERT_FALSE(fourth.said("Boh... io guarderei gli orari."));
  TEST_ASSERT_TRUE(fourth.said("cosa non torna alle 09:12?"));
  TEST_ASSERT_EQUAL(4, counter(state, "library_errors"));

  // Da 4 errori il primo aiuto è già quello esplicito.
  Reader fifth(state, "library_librarian", {kAccuse, kHelp, kA});
  TEST_ASSERT_FALSE(fifth.said("Boh... io guarderei gli orari."));
  TEST_ASSERT_TRUE(fifth.said("cosa non torna alle 09:12?"));
}

void test_bia_help_follows_the_errors() {
  engine::GameState state;
  set(state, "seen_library_arrival");
  const int help = 0, bye = 3;

  Reader met(state, "library_bia", {help, help, bye});
  TEST_ASSERT_TRUE(met.said("Come hai fatto ad arrivare LASSÙ?"));
  TEST_ASSERT_EQUAL_STRING("AIUTO|COSA LEGGI?|SCENDI?|CIAO", met.menus[0].c_str());
  TEST_ASSERT_TRUE(met.said("Boh... io guarderei gli orari."));
  TEST_ASSERT_TRUE(met.said("cosa non torna alle 09:12?"));
  TEST_ASSERT_EQUAL(1, flag(state, "bia_met_library"));

  Reader later(state, "library_bia", {help, bye});
  TEST_ASSERT_FALSE(later.said("LASSÙ"));
  TEST_ASSERT_FALSE(later.said("Boh... io guarderei gli orari."));
  TEST_ASSERT_TRUE(later.said("cosa non torna alle 09:12?"));
  TEST_ASSERT_EQUAL(1, flag(state, "heard_library_hint"));

  set(state, "library_errors", 4);
  Reader stuck(state, "library_bia", {help, bye});
  TEST_ASSERT_FALSE(stuck.said("Boh... io guarderei gli orari."));
  TEST_ASSERT_TRUE(stuck.said("cosa non torna alle 09:12?"));

  set(state, "memory_1");
  Reader cart(state, "library_bia", {help, bye});
  TEST_ASSERT_TRUE(cart.said("Forse va dove c'è il tempo."));
  set(state, "library_bookmark");
  Reader done(state, "library_bia", {help, bye});
  TEST_ASSERT_TRUE(done.said("Hai già fatto. Bravo."));
}

void test_right_answer_opens_the_ledger_and_gives_the_fragment() {
  engine::GameState state;
  set(state, "seen_library_arrival");
  game::StoryRoom room(scenes, state, synth);
  enter(room);

  const int answers[] = {kAccuse, kB};
  room.run("library_librarian");
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, answers, 2, "library_puzzle"));
  TEST_ASSERT_EQUAL(1, flag(state, "memory_1"));
  TEST_ASSERT_EQUAL(0, counter(state, "library_errors"));

  engine::GameState fresh;
  set(fresh, "seen_library_arrival");
  Reader solve(fresh, "library_librarian", {kAccuse, kB});
  TEST_ASSERT_TRUE(solve.said("Esatto."));
  TEST_ASSERT_TRUE(solve.said("Certe cose ricevono un nome solo dopo essere state trovate."));
  TEST_ASSERT_TRUE(solve.said("FRAMMENTO DI MEMORIA: NOME"));

  // Dopo la soluzione l'accusa sparisce dal menu e il primo argomento cambia.
  Reader after(fresh, "library_librarian", {0, 2});
  TEST_ASSERT_EQUAL_STRING("I NOMI?|ALTRO…|CIAO", after.menus[0].c_str());
  TEST_ASSERT_TRUE(after.said("Ha trovato la contraddizione."));
}

void test_clues_can_be_read_again_after_solving() {
  engine::GameState state;
  set(state, "seen_library_arrival");
  set(state, "memory_1");
  TEST_ASSERT_TRUE(Reader(state, "library_log").said("09:12 — INTERRUZIONE DI CORRENTE"));
  TEST_ASSERT_TRUE(Reader(state, "library_note").said("la porta dell'archivio non può aprirsi."));
  TEST_ASSERT_TRUE(Reader(state, "library_witness_a").said("09:10"));
  TEST_ASSERT_TRUE(Reader(state, "library_witness_b").said("09:12"));
  TEST_ASSERT_TRUE(Reader(state, "library_witness_c").said("09:15"));
  TEST_ASSERT_TRUE(Reader(state, "library_black_ledger").said("Un nome non basta a dire a chi appartieni."));
  TEST_ASSERT_EQUAL(1, flag(state, "memory_1"));
}

void test_librarian_comments_witness_c_only_once() {
  engine::GameState state;
  Reader first(state, "library_witness_c");
  TEST_ASSERT_TRUE(first.said("Chieda a ME."));
  TEST_ASSERT_EQUAL(1, flag(state, "heard_witness_c"));
  Reader second(state, "library_witness_c");
  TEST_ASSERT_TRUE(second.said("09:15"));
  TEST_ASSERT_FALSE(second.said("Chieda a ME."));
}

void test_cart_gives_the_bookmark_only_for_the_clock_book() {
  engine::GameState state;
  set(state, "seen_library_arrival");
  game::StoryRoom room(scenes, state, synth);
  enter(room);

  for (int wrong : {0, 2, 3}) {
    room.run("library_cart");
    TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, &wrong, 1));
    TEST_ASSERT_EQUAL(0, flag(state, "library_bookmark"));
  }
  const int clocks = 1;
  room.run("library_cart");
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, &clocks, 1, "library_cart"));
  TEST_ASSERT_EQUAL(1, flag(state, "library_bookmark"));
  TEST_ASSERT_EQUAL(0, counter(state, "library_errors"));

  Reader solved(state, "library_cart");
  TEST_ASSERT_EQUAL(1, solved.lines.size());
  TEST_ASSERT_EQUAL(0, solved.menus.size());
}

void test_objects_have_a_second_reading() {
  struct Case {
    const char* label;
    const char* seen;
    const char* first;
    const char* again;
  };
  const Case cases[] = {
      {"library_shelf_names", "ex_library_shelf_names", "Il tuo non c'è.", "ERMENEGILDO"},
      {"library_return_slot", "ex_library_return_slot", "NON È VENUTO NESSUNO", "Io non ho tasche."},
      {"library_bookend", "ex_library_bookend", "Non buttarlo.", "Non incoraggiarlo."},
      {"library_black_ledger", "ex_library_black_ledger", "punto interrogativo", "Bussi. Non risponde."},
  };
  for (const Case& c : cases) {
    engine::GameState state;
    Reader first(state, c.label);
    TEST_ASSERT_TRUE_MESSAGE(first.said(c.first), c.label);
    TEST_ASSERT_EQUAL_MESSAGE(1, flag(state, c.seen), c.label);
    for (int i = 0; i < 2; ++i) {
      Reader again(state, c.label);
      TEST_ASSERT_TRUE_MESSAGE(again.said(c.again), c.label);
      TEST_ASSERT_FALSE_MESSAGE(again.said(c.first), c.label);
    }
  }
}

void test_cat_clues_count_once_per_object() {
  engine::GameState state;
  set(state, "seen_library_arrival");
  game::StoryRoom room(scenes, state, synth);
  enter(room);

  const int t = 0, b = 1, g = 2, close = 3;
  const int drawers[] = {t, b, g, g, close};
  room.run("library_catalogue");
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, drawers, 5, "library_catalogue"));
  TEST_ASSERT_EQUAL(1, counter(state, "cat_clues"));
  TEST_ASSERT_EQUAL(1, flag(state, "ex_library_catalogue_c"));

  const int again[] = {g, close};
  room.run("library_catalogue");
  play(room, again, 2);
  TEST_ASSERT_EQUAL(1, counter(state, "cat_clues"));

  for (int i = 0; i < 3; ++i) {
    room.run("library_return_slot");
    play(room, nullptr, 0);
  }
  TEST_ASSERT_EQUAL(2, counter(state, "cat_clues"));
}

void test_exit_scene_plays_once_after_memory_1() {
  engine::GameState state;
  set(state, "seen_library_arrival");
  TEST_ASSERT_EQUAL(0, Reader(state, "library_exit").lines.size());

  set(state, "memory_1");
  game::StoryRoom room(scenes, state, synth);
  enter(room);
  for (int t = 0; t < 60 && !room.script_running(); ++t) hold(platform::BTN_RIGHT);
  hold(0);
  TEST_ASSERT_TRUE_MESSAGE(room.script_running(), "il trigger d'uscita non è scattato");
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, nullptr, 0, "library_exit"));
  TEST_ASSERT_EQUAL(1, flag(state, "seen_library_exit"));
  TEST_ASSERT_EQUAL_STRING("LIBRARY", room.room()->name);

  for (int t = 0; t < 120 && std::strcmp(room.room()->name, "LIBRARY") == 0; ++t) hold(platform::BTN_RIGHT);
  hold(0);
  TEST_ASSERT_EQUAL_STRING("HUB", room.room()->name);
  TEST_ASSERT_EQUAL(0, Reader(state, "library_exit").lines.size());
}

void test_cat_talk_library_ends() {
  engine::GameState state;
  Reader talk(state, "cat_talk_library");
  TEST_ASSERT_EQUAL(3, talk.lines.size());
  TEST_ASSERT_TRUE(talk.said("Che maleducati."));
}

// Ogni oggetto si raggiunge da un punto calpestabile, guardando nella direzione indicata.
void test_every_object_answers_from_where_you_stand() {
  using engine::Facing;
  struct Spot {
    const char* what;
    int x, y;
    Facing facing;
  };
  const Spot spots[] = {
      {"library_black_ledger", 240, 110, Facing::Up}, {"library_witness_a", 112, 180, Facing::Up},
      {"library_witness_b", 240, 180, Facing::Up},    {"library_witness_c", 368, 180, Facing::Up},
      {"library_shelf_names", 100, 80, Facing::Up},   {"library_bookend", 368, 80, Facing::Up},
      {"library_log", 430, 84, Facing::Right},        {"library_note", 430, 118, Facing::Right},
      {"library_return_slot", 430, 150, Facing::Right}, {"library_catalogue", 430, 250, Facing::Right},
      {"library_cart", 80, 215, Facing::Left},        {"library_librarian", 280, 115, Facing::Up},
      {"library_bia", 432, 84, Facing::Up},
  };
  for (const Spot& s : spots) {
    engine::GameState state;
    set(state, "seen_library_arrival");
    game::StoryRoom room(scenes, state, synth);
    enter(room);
    room.player().place(s.x, s.y);
    room.player().face(s.facing);
    tick(platform::BTN_A);
    TEST_ASSERT_TRUE_MESSAGE(room.script_running(), s.what);
  }

  // Bia sullo scaffale c'è solo dopo la scena d'arrivo.
  engine::GameState state;
  game::StoryRoom room(scenes, state, synth);
  enter(room);
  room.player().place(432, 84);
  room.player().face(Facing::Up);
  tick(platform::BTN_A);
  TEST_ASSERT_FALSE(room.script_running());
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_arrival_plays_when_entering_and_only_once);
  RUN_TEST(test_librarian_before_the_arrival_plays_it_first);
  RUN_TEST(test_wrong_answers_count_and_help_appears_after_two);
  RUN_TEST(test_bia_help_follows_the_errors);
  RUN_TEST(test_right_answer_opens_the_ledger_and_gives_the_fragment);
  RUN_TEST(test_clues_can_be_read_again_after_solving);
  RUN_TEST(test_librarian_comments_witness_c_only_once);
  RUN_TEST(test_cart_gives_the_bookmark_only_for_the_clock_book);
  RUN_TEST(test_objects_have_a_second_reading);
  RUN_TEST(test_cat_clues_count_once_per_object);
  RUN_TEST(test_exit_scene_plays_once_after_memory_1);
  RUN_TEST(test_cat_talk_library_ends);
  RUN_TEST(test_every_object_answers_from_where_you_stand);
  return UNITY_END();
}
