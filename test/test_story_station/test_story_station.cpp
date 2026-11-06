#include <unity.h>

#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include "../support/story_harness.h"
#include "engine/script_vm.h"
#include "engine/save.h"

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

// Legge uno script senza stanza né grafica: tiene il testo delle battute e dei menu.
class Reader : public engine::ScriptHost {
 public:
  std::vector<std::string> lines;
  std::vector<std::string> menus;  // opzioni visibili di ogni scelta, separate da '|'
  std::vector<std::string> rooms;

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
  void room(const char* name, const char* spawn) override { rooms.push_back(std::string(name) + " " + spawn); }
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
  room.start_in("STATION", "from_hub");
  scenes.start(&room);
}

void hold(uint8_t buttons) {
  fake::set_buttons(buttons);
  for (int ms = 0; ms < 33; ++ms) input.poll(++now);
  input.update();
  scenes.update(input);
}

// Menu del Clockkeeper: ORDINA LE SCHEDE / GLI OROLOGI? / LA PIOGGIA? / ALTRO…
// Ogni scelta delle schede: IL BADGE / IL DISEGNO DEL GATTO / LA PIOGGIA / CHIEDI AIUTO A BIA
constexpr int kCards = 0, kBadge = 0, kDrawing = 1, kRain = 2, kHelp = 3;
// C03: TIENILO / GUARDA MEGLIO, poi il bacino: SÌ / NON ORA
constexpr int kKeep = 0, kLook = 1, kYes = 0, kNotNow = 1;
constexpr const char* kPicks = "IL BADGE|IL DISEGNO DEL GATTO|LA PIOGGIA";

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
  snapshot(room, "station_arrival");
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, nullptr, 0));
  TEST_ASSERT_EQUAL(1, flag(state, "seen_station_arrival"));
  snapshot(room, "station_room");

  engine::GameState fresh;
  Reader scene(fresh, "station_arrival");
  TEST_ASSERT_TRUE(scene.said("Io comincio sempre dalla fine."));
  TEST_ASSERT_TRUE(scene.said("Ha parlato troppo poco di IdP."));
  TEST_ASSERT_TRUE(scene.said("lmao."));
  TEST_ASSERT_EQUAL(0, Reader(fresh, "station_arrival").lines.size());
}

void test_clockkeeper_before_the_arrival_plays_it_first() {
  engine::GameState state;
  Reader talk(state, "station_clockkeeper");
  TEST_ASSERT_TRUE(talk.said("Arrivederci!"));
  TEST_ASSERT_TRUE(talk.said("lmao."));
  TEST_ASSERT_EQUAL(0, talk.menus.size());
  TEST_ASSERT_EQUAL(1, flag(state, "seen_station_arrival"));
}

void test_wrong_order_counts_resets_and_help_appears_after_two() {
  engine::GameState state;
  set(state, "seen_station_arrival");

  Reader first(state, "station_clockkeeper", {kCards, kDrawing});
  TEST_ASSERT_EQUAL_STRING(kPicks, first.menus[1].c_str());
  TEST_ASSERT_TRUE(first.said("Il tempo non è d'accordo."));
  TEST_ASSERT_TRUE(first.said("Parti dall'indizio di mezzo."));
  TEST_ASSERT_EQUAL(1, counter(state, "clock_errors"));

  // Sbagliare alla seconda scelta conta come errore e si ricomincia dalla prima.
  Reader second(state, "station_clockkeeper", {kCards, kBadge, kRain});
  TEST_ASSERT_EQUAL(2, counter(state, "clock_errors"));
  TEST_ASSERT_EQUAL(0, flag(state, "memory_2"));

  Reader third(state, "station_clockkeeper", {kCards, kHelp, kHelp, kBadge, kDrawing, kBadge});
  TEST_ASSERT_TRUE(third.said("Cosa viene prima?"));
  TEST_ASSERT_EQUAL_STRING("IL BADGE|IL DISEGNO DEL GATTO|LA PIOGGIA|CHIEDI AIUTO A BIA", third.menus[1].c_str());
  TEST_ASSERT_TRUE(third.said("Forse il disegno sta in mezzo."));
  TEST_ASSERT_TRUE(third.said("dopo il badge, prima della pioggia"));
  TEST_ASSERT_EQUAL(6, third.menus.size());
  TEST_ASSERT_EQUAL(3, counter(state, "clock_errors"));
  TEST_ASSERT_EQUAL(0, flag(state, "memory_2"));

  // L'aiuto si può chiedere anche alla seconda e alla terza scelta.
  Reader fourth(state, "station_clockkeeper", {kCards, kBadge, kHelp, kDrawing, kDrawing});
  TEST_ASSERT_TRUE(fourth.said("Forse il disegno sta in mezzo."));
  TEST_ASSERT_FALSE(fourth.said("dopo il badge, prima della pioggia"));
  TEST_ASSERT_EQUAL(4, counter(state, "clock_errors"));

  // Da 4 errori il primo aiuto è già quello esplicito.
  Reader fifth(state, "station_clockkeeper", {kCards, kHelp, kRain});
  TEST_ASSERT_FALSE(fifth.said("Forse il disegno sta in mezzo."));
  TEST_ASSERT_TRUE(fifth.said("dopo il badge, prima della pioggia"));
  TEST_ASSERT_EQUAL(5, counter(state, "clock_errors"));
  TEST_ASSERT_EQUAL(0, flag(state, "cat_drawing"));
}

void test_right_order_gives_the_drawing_and_the_second_seal() {
  engine::GameState state;
  set(state, "seen_station_arrival");
  game::StoryRoom room(scenes, state, synth);
  enter(room);

  const int answers[] = {kCards, kBadge, kDrawing, kRain, kKeep, kYes};
  room.run("station_clockkeeper");
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, answers, 6, "station_cards"));
  TEST_ASSERT_EQUAL(1, flag(state, "memory_2"));
  TEST_ASSERT_EQUAL(1, flag(state, "cat_drawing"));
  TEST_ASSERT_EQUAL(0, flag(state, "saw_heart"));
  TEST_ASSERT_EQUAL(1, flag(state, "kiss_2"));
  TEST_ASSERT_EQUAL(0, counter(state, "clock_errors"));
  snapshot(room, "station_solved");

  engine::GameState fresh;
  set(fresh, "seen_station_arrival");
  Reader solve(fresh, "station_clockkeeper", {kCards, kBadge, kDrawing, kRain, kKeep, kYes});
  TEST_ASSERT_EQUAL_STRING(kPicks, solve.menus[3].c_str());
  TEST_ASSERT_EQUAL_STRING("TIENILO|GUARDA MEGLIO", solve.menus[4].c_str());
  TEST_ASSERT_EQUAL_STRING("SÌ|NON ORA", solve.menus[5].c_str());
  TEST_ASSERT_TRUE(solve.said("OGGETTO TROVATO: DUE GATTINI SU POST-IT ROSA."));
  // Accenno a Kuromi, così viene voglia di tornare al tavolino dopo il sigillo.
  TEST_ASSERT_TRUE(solve.said("Boh, quella non la voglio. È brutta. L'ho lasciata lì."));
  TEST_ASSERT_TRUE(solve.said("Perché fate gli strani tutti e due per un foglio?"));
  TEST_ASSERT_TRUE(solve.said("Mwah. Bravo, scemo."));
  TEST_ASSERT_TRUE(solve.said("FRAMMENTO DI MEMORIA: TEMPO"));
  TEST_ASSERT_FALSE(solve.said("piccolo cuore"));

  // Dopo la soluzione le schede spariscono dal menu e il primo argomento cambia.
  Reader after(fresh, "station_clockkeeper", {0, 2, 1});
  TEST_ASSERT_EQUAL_STRING("GLI OROLOGI?|LA PIOGGIA?|ALTRO…", after.menus[0].c_str());
  TEST_ASSERT_TRUE(after.said("Grazie per domani."));
  TEST_ASSERT_TRUE(after.said("Hai capito cosa intendo."));
}

void test_looking_closer_shows_the_heart() {
  engine::GameState state;
  set(state, "seen_station_arrival");
  Reader look(state, "station_clockkeeper", {kCards, kBadge, kDrawing, kRain, kLook, kNotNow});
  TEST_ASSERT_TRUE(look.said("Sul retro c'è un piccolo cuore."));
  TEST_ASSERT_EQUAL(1, flag(state, "saw_heart"));
  TEST_ASSERT_EQUAL(1, flag(state, "cat_drawing"));
  TEST_ASSERT_EQUAL(1, flag(state, "memory_2"));
  TEST_ASSERT_EQUAL(0, flag(state, "kiss_2"));
  TEST_ASSERT_TRUE(look.said("Te lo tengo da parte."));
}

void test_postponed_kiss_waits_in_bias_menu() {
  engine::GameState state;
  set(state, "seen_station_arrival");
  const int help = 0, macs = 1;

  Reader met(state, "station_bia", {macs, 2});
  TEST_ASSERT_TRUE(met.said("Sei DENTRO la vetrina."));
  TEST_ASSERT_EQUAL_STRING("AIUTO|I MAC VECCHI?|CIAO", met.menus[0].c_str());
  TEST_ASSERT_TRUE(met.said("È un \"non chiedere\"."));
  TEST_ASSERT_TRUE(met.said("È finta, quindi non bagna."));
  TEST_ASSERT_EQUAL(1, flag(state, "bia_met_station"));

  Reader cards(state, "station_clockkeeper", {kCards, kBadge, kDrawing, kRain, kKeep, kNotNow});
  TEST_ASSERT_EQUAL(1, flag(state, "memory_2"));
  TEST_ASSERT_EQUAL(0, flag(state, "kiss_2"));

  Reader later(state, "station_bia", {help, 2, kNotNow});
  TEST_ASSERT_FALSE(later.said("DENTRO la vetrina"));
  TEST_ASSERT_EQUAL_STRING("AIUTO|I MAC VECCHI?|BACINO?|CIAO", later.menus[0].c_str());
  TEST_ASSERT_TRUE(later.said("Quello che si è fermato."));
  TEST_ASSERT_EQUAL(0, flag(state, "kiss_2"));

  Reader kiss(state, "station_bia", {2, kYes});
  TEST_ASSERT_TRUE(kiss.said("Mwah. Bravo, scemo."));
  TEST_ASSERT_EQUAL(1, flag(state, "kiss_2"));

  Reader done(state, "station_bia", {2});
  TEST_ASSERT_EQUAL_STRING("AIUTO|I MAC VECCHI?|CIAO", done.menus[0].c_str());
}

void test_bia_help_follows_the_errors() {
  engine::GameState state;
  set(state, "seen_station_arrival");
  set(state, "bia_met_station");
  const int help = 0, bye = 2;

  Reader first(state, "station_bia", {help, help, bye});
  TEST_ASSERT_TRUE(first.said("Forse il disegno sta in mezzo."));
  TEST_ASSERT_TRUE(first.said("dopo il badge, prima della pioggia"));

  Reader later(state, "station_bia", {help, bye});
  TEST_ASSERT_TRUE(later.said("Forse il disegno sta in mezzo."));
  TEST_ASSERT_FALSE(later.said("dopo il badge, prima della pioggia"));

  set(state, "clock_errors", 4);
  Reader stuck(state, "station_bia", {help, bye});
  TEST_ASSERT_FALSE(stuck.said("Forse il disegno sta in mezzo."));
  TEST_ASSERT_TRUE(stuck.said("dopo il badge, prima della pioggia"));

  set(state, "memory_2");
  set(state, "kiss_2");
  Reader ticket(state, "station_bia", {help, bye});
  TEST_ASSERT_TRUE(ticket.said("Guarda gli orologi."));
  set(state, "station_ticket");
  Reader all(state, "station_bia", {help, bye});
  TEST_ASSERT_TRUE(all.said("Hai già fatto. Il disegno è tuo."));
}

void test_ticket_machine_prints_only_for_1711() {
  engine::GameState state;
  set(state, "seen_station_arrival");
  game::StoryRoom room(scenes, state, synth);
  enter(room);

  const int at0912 = 0, at1711 = 1, at2500 = 2, cancel = 3;
  for (int wrong : {at0912, at2500, cancel}) {
    room.run("station_ticket_machine");
    TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, &wrong, 1));
    TEST_ASSERT_EQUAL(0, flag(state, "station_ticket"));
  }
  TEST_ASSERT_TRUE(Reader(state, "station_ticket_machine", {at2500}).said("È un'età."));
  TEST_ASSERT_EQUAL(0, flag(state, "station_ticket"));

  room.run("station_ticket_machine");
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, &at1711, 1, "station_ticket"));
  TEST_ASSERT_EQUAL(1, flag(state, "station_ticket"));
  TEST_ASSERT_EQUAL(0, counter(state, "clock_errors"));
  TEST_ASSERT_EQUAL(0, flag(state, "memory_2"));

  Reader solved(state, "station_ticket_machine");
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
      {"station_weather_terminal", "ex_station_weather_terminal", "PROTOCOLLO PIOGGIA ATTIVO.", "OAUTH"},
      {"station_clock_right", "ex_station_clock_right", "PRESTO", "QUASI"},
      {"station_signs", "ex_station_signs", "MILANO. ZÜRICH. MILANO.", "Bel vandalismo."},
      {"station_bench", "ex_station_bench", "Ho dei principi.", "Non è successo niente."},
      {"station_puddle", "ex_station_puddle", "Il gatto non c'è.", "Visto? La luce."},
      {"station_lost_property", "ex_station_lost_property", "medaglietta senza nome", "Piano."},
      {"station_vending", "ex_station_vending", "SNACK MISTERIOSO", "Colpa dell'inflazione."},
      {"station_table", "ex_station_table", "Non si stacca. Non ancora.", "Normalmente."},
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

void test_objects_change_after_the_drawing() {
  engine::GameState state;
  TEST_ASSERT_TRUE(Reader(state, "station_clock_middle").said("17:11"));
  set(state, "memory_2");
  set(state, "cat_drawing");
  Reader clock(state, "station_clock_middle");
  TEST_ASSERT_TRUE(clock.said("Ha ripreso a ticchettare."));
  // STORIA §5: l'ora del biglietto resta leggibile anche dopo che l'orologio è ripartito.
  TEST_ASSERT_TRUE(clock.said("17:11"));
  Reader table(state, "station_table");
  TEST_ASSERT_TRUE(table.said("Il tavolino è vuoto."));
  TEST_ASSERT_EQUAL(0, flag(state, "ex_station_table"));
}

void test_cat_clues_count_once_per_object() {
  engine::GameState state;
  set(state, "seen_station_arrival");
  game::StoryRoom room(scenes, state, synth);
  enter(room);

  for (int i = 0; i < 3; ++i) {
    room.run("station_puddle");
    TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, nullptr, 0));
  }
  TEST_ASSERT_EQUAL(1, counter(state, "cat_clues"));
  for (int i = 0; i < 3; ++i) {
    room.run("station_lost_property");
    TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, nullptr, 0));
  }
  TEST_ASSERT_EQUAL(2, counter(state, "cat_clues"));
}

void test_exit_scene_plays_once_after_memory_2_and_takes_the_train() {
  engine::GameState state;
  set(state, "seen_station_arrival");
  TEST_ASSERT_EQUAL(0, Reader(state, "station_exit").lines.size());

  set(state, "memory_2");
  set(state, "seen_hub_return_2");
  game::StoryRoom room(scenes, state, synth);
  enter(room);
  for (int t = 0; t < 60 && !room.script_running(); ++t) hold(platform::BTN_LEFT);
  hold(0);
  TEST_ASSERT_TRUE_MESSAGE(room.script_running(), "il trigger d'uscita non è scattato");
  TEST_ASSERT_EQUAL_STRING("STATION", room.room()->name);
  snapshot(room, "station_exit");
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, nullptr, 0));
  TEST_ASSERT_EQUAL(1, flag(state, "seen_station_exit"));
  TEST_ASSERT_EQUAL_STRING("HUB", room.room()->name);

  Reader again(state, "station_exit");
  TEST_ASSERT_EQUAL(0, again.lines.size());
  TEST_ASSERT_EQUAL(0, again.rooms.size());
}

void test_kuromi_waits_for_the_return_and_can_be_left_then_collected() {
  engine::GameState state;
  set(state, "cat_drawing");
  set(state, "memory_2");
  Reader first(state, "station_table");
  TEST_ASSERT_FALSE(first.said("Kuromi"));
  TEST_ASSERT_TRUE(first.menus.empty());

  set(state, "seen_station_exit");
  Reader later(state, "station_table", {1});
  TEST_ASSERT_TRUE(later.said("Kuromi"));
  TEST_ASSERT_EQUAL(0, flag(state, "kuromi_kept"));
  Reader take(state, "station_table", {0});
  TEST_ASSERT_TRUE(take.said("Sei tornato a prenderla."));
  TEST_ASSERT_EQUAL(1, flag(state, "kuromi_kept"));
  Reader empty(state, "station_table");
  TEST_ASSERT_TRUE(empty.said("Il tavolino è vuoto."));
  TEST_ASSERT_TRUE(empty.menus.empty());
}

void test_returning_for_kuromi_saves_the_pickup() {
  fake::clear_save();
  engine::GameState state;
  set(state, "seen_station_arrival");
  set(state, "memory_1");
  set(state, "memory_2");
  set(state, "cat_drawing");
  set(state, "seen_hub_return_2");
  game::StoryRoom room(scenes, state, synth);
  enter(room);
  TEST_ASSERT_TRUE(room.run("station_exit"));
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, nullptr, 0));
  TEST_ASSERT_EQUAL_STRING("HUB", room.room()->name);
  TEST_ASSERT_TRUE(room.run("hub_passage_station"));
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, nullptr, 0));
  TEST_ASSERT_EQUAL_STRING("STATION", room.room()->name);
  for (int t = 0; t < 120 && scenes.transitioning(); ++t) tick();
  TEST_ASSERT_FALSE(scenes.transitioning());
  room.player().place(240, 222);
  room.player().face(engine::Facing::Down);
  tick(platform::BTN_A);
  const int take = 0;
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, &take, 1));
  TEST_ASSERT_EQUAL(1, flag(state, "kuromi_kept"));

  engine::GameState saved;
  engine::SavePoint where;
  TEST_ASSERT_TRUE(engine::load_game(saved, where));
  TEST_ASSERT_EQUAL(1, flag(saved, "kuromi_kept"));
  TEST_ASSERT_EQUAL_STRING("STATION", where.room);
}

void test_finale_remembers_kuromi_only_if_collected() {
  engine::GameState state;
  Reader without(state, "finale_drawing", {0, 0});
  TEST_ASSERT_TRUE(without.said("Quello triste e poi quello felice. Sui post-it rosa."));
  TEST_ASSERT_FALSE(without.said("Tu sei tornato indietro a prenderla."));
  set(state, "kuromi_kept");
  Reader with(state, "finale_drawing", {0, 0});
  TEST_ASSERT_TRUE(with.said("Tu sei tornato indietro a prenderla."));
}

void test_leaving_before_the_seal_just_walks_out() {
  engine::GameState state;
  set(state, "seen_station_arrival");
  game::StoryRoom room(scenes, state, synth);
  enter(room);
  for (int t = 0; t < 120 && std::strcmp(room.room()->name, "STATION") == 0; ++t) hold(platform::BTN_LEFT);
  hold(0);
  TEST_ASSERT_EQUAL_STRING("HUB", room.room()->name);
  TEST_ASSERT_EQUAL(0, flag(state, "seen_station_exit"));
}

void test_cat_in_the_station() {
  engine::GameState state;
  Reader talk(state, "cat_interact_station", {0});
  TEST_ASSERT_EQUAL_STRING("PARLA|ACCAREZZA", talk.menus[0].c_str());
  TEST_ASSERT_EQUAL(3, talk.lines.size());
  TEST_ASSERT_TRUE(talk.said("Per principio."));

  Reader pet(state, "cat_interact_station", {1});
  TEST_ASSERT_EQUAL(1, counter(state, "cat_pets"));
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
      {"station_signs (MILANO)", 80, 80, Facing::Up},   {"station_signs (ZÜRICH)", 208, 80, Facing::Up},
      {"station_signs (MILANO 2)", 336, 80, Facing::Up}, {"station_clock_left", 112, 110, Facing::Up},
      {"station_clock_middle", 240, 110, Facing::Up},    {"station_clock_right", 368, 110, Facing::Up},
      {"station_bench", 80, 130, Facing::Left},          {"station_lost_property", 80, 245, Facing::Left},
      {"station_puddle", 112, 280, Facing::Left},        {"station_table", 240, 222, Facing::Down},
      {"station_weather_terminal", 400, 118, Facing::Right}, {"station_ticket_machine", 400, 150, Facing::Right},
      {"station_vending", 400, 182, Facing::Right},      {"station_shop_window", 368, 220, Facing::Down},
      {"station_clockkeeper", 240, 172, Facing::Up},     {"station_bia", 400, 220, Facing::Down},
      {"cat", 210, 250, Facing::Left},
  };
  for (const Spot& s : spots) {
    engine::GameState state;
    set(state, "seen_station_arrival");
    game::StoryRoom room(scenes, state, synth);
    enter(room);
    room.player().place(s.x, s.y);
    room.player().face(s.facing);
    tick(platform::BTN_A);
    TEST_ASSERT_TRUE_MESSAGE(room.script_running(), s.what);
  }

  // Bia nella vetrina c'è solo dopo la scena d'arrivo: prima, lì davanti c'è solo la vetrina.
  for (int arrived = 0; arrived < 2; ++arrived) {
    engine::GameState state;
    set(state, "seen_station_arrival", arrived);
    game::StoryRoom room(scenes, state, synth);
    enter(room);
    room.player().place(400, 220);
    room.player().face(Facing::Down);
    tick(platform::BTN_A);
    const int bye = 2;
    TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, &bye, 1));
    TEST_ASSERT_EQUAL(arrived, flag(state, "bia_met_station"));
  }
}

// Si cammina dall'ingresso fino a ogni oggetto senza restare incastrati.
void test_the_room_is_walkable_from_the_entrance() {
  engine::GameState state;
  set(state, "seen_station_arrival");
  game::StoryRoom room(scenes, state, synth);
  enter(room);
  for (int t = 0; t < 20; ++t) hold(platform::BTN_RIGHT);
  for (int t = 0; t < 80; ++t) hold(platform::BTN_DOWN);
  hold(0);
  TEST_ASSERT_GREATER_THAN(250, room.player().y());
  for (int t = 0; t < 200; ++t) hold(platform::BTN_RIGHT);
  hold(0);
  TEST_ASSERT_GREATER_THAN(300, room.player().x());
  for (int t = 0; t < 120; ++t) hold(platform::BTN_UP);
  hold(0);
  TEST_ASSERT_LESS_THAN(120, room.player().y());
}

void test_station_scenery_with_dialogue_and_kuromi() {
  engine::GameState state;
  set(state, "seen_station_arrival");
  game::StoryRoom room(scenes, state, synth);
  enter(room);
  for (int t = 0; t < 40; ++t) tick();
  snapshot(room, "station_rain_room");
  room.run("station_clock_middle");
  for (int t = 0; t < 40; ++t) tick();
  snapshot(room, "station_clock_dialogue");
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, nullptr, 0));

  set(state, "memory_2");
  set(state, "cat_drawing");
  set(state, "seen_station_exit");
  enter(room);
  room.player().place(240, 222);
  room.player().face(engine::Facing::Down);
  for (int t = 0; t < 40; ++t) tick();
  snapshot(room, "station_return_table");
  tick(platform::BTN_A);
  for (int t = 0; t < 40; ++t) tick();
  snapshot(room, "station_kuromi_dialogue");
  const int leave = 1;
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, &leave, 1));
  TEST_ASSERT_EQUAL(0, flag(state, "kuromi_kept"));
  snapshot(room, "station_kuromi_left");
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_arrival_plays_when_entering_and_only_once);
  RUN_TEST(test_clockkeeper_before_the_arrival_plays_it_first);
  RUN_TEST(test_wrong_order_counts_resets_and_help_appears_after_two);
  RUN_TEST(test_right_order_gives_the_drawing_and_the_second_seal);
  RUN_TEST(test_looking_closer_shows_the_heart);
  RUN_TEST(test_postponed_kiss_waits_in_bias_menu);
  RUN_TEST(test_bia_help_follows_the_errors);
  RUN_TEST(test_ticket_machine_prints_only_for_1711);
  RUN_TEST(test_objects_have_a_second_reading);
  RUN_TEST(test_objects_change_after_the_drawing);
  RUN_TEST(test_cat_clues_count_once_per_object);
  RUN_TEST(test_exit_scene_plays_once_after_memory_2_and_takes_the_train);
  RUN_TEST(test_kuromi_waits_for_the_return_and_can_be_left_then_collected);
  RUN_TEST(test_returning_for_kuromi_saves_the_pickup);
  RUN_TEST(test_finale_remembers_kuromi_only_if_collected);
  RUN_TEST(test_leaving_before_the_seal_just_walks_out);
  RUN_TEST(test_cat_in_the_station);
  RUN_TEST(test_every_object_answers_from_where_you_stand);
  RUN_TEST(test_the_room_is_walkable_from_the_entrance);
  RUN_TEST(test_station_scenery_with_dialogue_and_kuromi);
  return UNITY_END();
}
