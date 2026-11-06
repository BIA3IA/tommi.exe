#include <unity.h>

#include <algorithm>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include "../support/story_harness.h"
#include "engine/script_vm.h"
#include "engine/save.h"
#include "game/station_effects.h"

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
// Menu delle schede: METTILE IN FILA / RILEGGI / (CHIEDI AIUTO A BIA) / LASCIA STARE
constexpr int kCards = 0, kLineUp = 0, kReread = 1, kHelp = 2;
// C03: TIENILO / GUARDA MEGLIO, poi il bacino: SÌ / NON ORA
constexpr int kKeep = 0, kLook = 1, kYes = 0, kNotNow = 1;
// Ogni orologio: AVANTI / INDIETRO / LASCIA
constexpr int kForward = 0, kBack = 1, kLeave = 2;
constexpr const char* kPicks = "IL BADGE|STUDYQUEST|IL DISEGNO DEL GATTO|LA PIOGGIA";
constexpr const char* kTurn = "AVANTI|INDIETRO|LASCIA";

// Indici visibili delle tre scelte per mettere in fila `order` (B, S, D, P): le schede già
// messe spariscono dal menu.
std::vector<int> picks(const char* order) {
  std::string left = "BSDP";
  std::vector<int> out;
  for (int i = 0; i < 3; ++i) {
    const auto at = left.find(order[i]);
    out.push_back(static_cast<int>(at));
    left.erase(at, 1);
  }
  return out;
}

std::vector<int> cards(const char* order, std::vector<int> before = {kCards, kLineUp}) {
  for (int pick : picks(order)) before.push_back(pick);
  return before;
}

// Soluzione degli orologi: sinistra 4 passi avanti, mezzo fermo, destra 3 indietro.
std::vector<int> turn(int presses, int direction, std::vector<int> after = {kLeave}) {
  std::vector<int> out(presses, direction);
  out.insert(out.end(), after.begin(), after.end());
  return out;
}

engine::GameState clocks_ready() {
  engine::GameState state;
  set(state, "seen_station_arrival");
  set(state, "station_cards_done");
  set(state, "ex_station_clock_middle");
  set(state, "ex_station_clock_right");
  return state;
}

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

void test_wrong_order_counts_and_help_appears_after_two() {
  engine::GameState state;
  set(state, "seen_station_arrival");

  // L'ordine "naturale" non va: l'errore si scopre solo a fila finita.
  Reader first(state, "station_clockkeeper", cards("BSD"));
  TEST_ASSERT_EQUAL_STRING("METTILE IN FILA|RILEGGI|LASCIA STARE", first.menus[1].c_str());
  TEST_ASSERT_EQUAL_STRING(kPicks, first.menus[2].c_str());
  TEST_ASSERT_EQUAL_STRING("STUDYQUEST|IL DISEGNO DEL GATTO|LA PIOGGIA", first.menus[3].c_str());
  TEST_ASSERT_EQUAL_STRING("IL DISEGNO DEL GATTO|LA PIOGGIA", first.menus[4].c_str());
  TEST_ASSERT_TRUE(first.said("GDG AI HACK, TEMA: BRAINER"));
  TEST_ASSERT_TRUE(first.said("Non ha vinto."));
  TEST_ASSERT_TRUE(first.said("Il tempo non è d'accordo."));
  TEST_ASSERT_EQUAL(1, counter(state, "clock_errors"));

  // Rileggere e lasciar stare non contano come errori.
  Reader reread(state, "station_clockkeeper", {kCards, kReread, 2});
  TEST_ASSERT_TRUE(reread.said("NÉ PER PRIMA, NÉ PER ULTIMA."));
  TEST_ASSERT_TRUE(reread.said("Tanto il tempo ce l'ho."));
  TEST_ASSERT_EQUAL(1, counter(state, "clock_errors"));

  Reader second(state, "station_clockkeeper", cards("SPD"));
  TEST_ASSERT_EQUAL(2, counter(state, "clock_errors"));
  TEST_ASSERT_EQUAL(0, flag(state, "station_cards_done"));

  Reader third(state, "station_clockkeeper", cards("PSB", {kCards, kHelp, kHelp, kLineUp}));
  TEST_ASSERT_EQUAL_STRING("METTILE IN FILA|RILEGGI|CHIEDI AIUTO A BIA|LASCIA STARE", third.menus[1].c_str());
  TEST_ASSERT_TRUE(third.said("io partirei dalla pioggia"));
  TEST_ASSERT_TRUE(third.said("Quindi la pioggia è seconda."));
  TEST_ASSERT_EQUAL(3, counter(state, "clock_errors"));

  // Il primo aiuto, in una conversazione nuova, torna a essere quello vago.
  Reader fourth(state, "station_clockkeeper", cards("BPS", {kCards, kHelp, kLineUp}));
  TEST_ASSERT_TRUE(fourth.said("io partirei dalla pioggia"));
  TEST_ASSERT_FALSE(fourth.said("Quindi la pioggia è seconda."));
  TEST_ASSERT_EQUAL(4, counter(state, "clock_errors"));

  // Da 4 errori il primo aiuto è già quello esplicito.
  Reader fifth(state, "station_clockkeeper", {kCards, kHelp, 3});
  TEST_ASSERT_FALSE(fifth.said("io partirei dalla pioggia"));
  TEST_ASSERT_TRUE(fifth.said("Quindi la pioggia è seconda."));
  TEST_ASSERT_EQUAL(0, flag(state, "station_cards_done"));
  TEST_ASSERT_EQUAL(0, flag(state, "cat_drawing"));
}

// Tutte le 24 file possibili: una sola apre gli orologi.
void test_only_one_order_of_the_cards_works() {
  const char* letters = "BSDP";
  int solved = 0;
  std::string winner;
  std::string order = letters;
  std::sort(order.begin(), order.end());
  do {
    engine::GameState state;
    set(state, "seen_station_arrival");
    Reader run(state, "station_clockkeeper", cards(order.c_str()));
    if (flag(state, "station_cards_done")) {
      ++solved;
      winner = order;
      TEST_ASSERT_EQUAL(0, counter(state, "clock_errors"));
    } else {
      TEST_ASSERT_EQUAL(1, counter(state, "clock_errors"));
    }
    TEST_ASSERT_EQUAL(0, flag(state, "memory_2"));
  } while (std::next_permutation(order.begin(), order.end()));
  TEST_ASSERT_EQUAL(1, solved);
  TEST_ASSERT_EQUAL_STRING("SPBD", winner.c_str());
}

void test_right_order_opens_the_clocks_but_not_the_seal() {
  engine::GameState state;
  set(state, "seen_station_arrival");
  Reader solve(state, "station_clockkeeper", cards("SPB"));
  TEST_ASSERT_EQUAL(1, flag(state, "station_cards_done"));
  TEST_ASSERT_EQUAL(0, flag(state, "memory_2"));
  TEST_ASSERT_EQUAL(0, flag(state, "cat_drawing"));
  TEST_ASSERT_TRUE(solve.said("Adesso gli orologi."));
  TEST_ASSERT_TRUE(solve.said("un'ora per ogni treno delle schede"));
  TEST_ASSERT_TRUE(solve.said("Il doppio di quanto l'altro è indietro."));
  TEST_ASSERT_FALSE(solve.said("DUE GATTINI"));

  // Le schede spariscono dal menu; gli orologi ripetono le regole.
  Reader rules(state, "station_clockkeeper", {0, 2, 1});
  TEST_ASSERT_EQUAL_STRING("GLI OROLOGI?|LA PIOGGIA?|ALTRO…", rules.menus[0].c_str());
  TEST_ASSERT_TRUE(rules.said("Quello che ricorda si è fermato nel momento giusto."));
}

void test_clocks_stay_still_until_the_cards_are_done() {
  engine::GameState state;
  set(state, "seen_station_arrival");
  for (const char* label : {"station_clock_left", "station_clock_middle", "station_clock_right"}) {
    Reader look(state, label);
    TEST_ASSERT_TRUE_MESSAGE(look.menus.empty(), label);
  }
  TEST_ASSERT_TRUE(Reader(state, "station_clock_left").said("le nove e undici"));
  TEST_ASSERT_EQUAL(0, counter(state, "clock_left"));
}

void test_clocks_turn_both_ways_and_wrap_around() {
  engine::GameState state = clocks_ready();
  Reader left(state, "station_clock_left", turn(1, kBack));
  TEST_ASSERT_EQUAL_STRING(kTurn, left.menus[0].c_str());
  TEST_ASSERT_TRUE(left.said("le nove e undici"));
  TEST_ASSERT_TRUE(left.said("le otto e undici"));
  TEST_ASSERT_EQUAL(11, counter(state, "clock_left"));
  Reader again(state, "station_clock_left", turn(2, kForward));
  TEST_ASSERT_TRUE(again.said("le dieci e undici"));
  TEST_ASSERT_EQUAL(1, counter(state, "clock_left"));
  Reader right(state, "station_clock_right", turn(9, kForward));
  TEST_ASSERT_TRUE(right.said("l'una e undici"));
  TEST_ASSERT_TRUE(right.said("le dodici e undici"));
  TEST_ASSERT_EQUAL(9, counter(state, "clock_right"));
  TEST_ASSERT_EQUAL(0, flag(state, "memory_2"));
}

// Quello che dice lo script e quello che disegna la stanza sono la stessa ora.
void test_clock_words_match_the_drawn_hands() {
  const char* words[] = {"le dodici", "l'una", "le due", "le tre", "le quattro", "le cinque",
                         "le sei", "le sette", "le otto", "le nove", "le dieci", "le undici"};
  const char* labels[] = {"station_clock_left", "station_clock_middle", "station_clock_right"};
  const char* counters[] = {"clock_left", "clock_middle", "clock_right"};
  for (int c = 0; c < 3; ++c) {
    for (int steps = 0; steps < 12; ++steps) {
      engine::GameState state = clocks_ready();
      set(state, counters[c], steps);
      Reader look(state, labels[c], {kLeave});
      const std::string expected = std::string("segnano ") + words[game::StationEffects::clock_hour(c, steps)] + " e undici";
      TEST_ASSERT_TRUE_MESSAGE(look.said(expected.c_str()), expected.c_str());
    }
  }
}

// Ogni combinazione delle tre lancette: solo l'una, le cinque e l'una sciolgono il tempo.
void test_only_the_agreed_time_solves_the_clocks() {
  int solved = 0;
  for (int l = 0; l < 12; ++l) {
    for (int m = 0; m < 12; ++m) {
      for (int r = 0; r < 12; ++r) {
        engine::GameState state = clocks_ready();
        set(state, "clock_left", l);
        set(state, "clock_middle", (m + 11) % 12);
        set(state, "clock_right", r);
        const bool expected = l == 4 && m == 0 && r == 9;
        std::vector<int> answers = expected ? std::vector<int>{kForward, kKeep, kYes} : turn(1, kForward);
        Reader press(state, "station_clock_middle", answers);
        TEST_ASSERT_EQUAL(expected, flag(state, "memory_2"));
        solved += flag(state, "memory_2");
      }
    }
  }
  TEST_ASSERT_EQUAL(1, solved);
  TEST_ASSERT_EQUAL_STRING("1:5:1", (std::to_string(game::StationEffects::clock_hour(0, 4)) + ":" +
                                     std::to_string(game::StationEffects::clock_hour(1, 0)) + ":" +
                                     std::to_string(game::StationEffects::clock_hour(2, 9))).c_str());
}

void test_tempting_wrong_answers_do_not_solve() {
  // Tutti sulle cinque; i fusi orari (Zurigo ha la stessa ora di Milano); solo la sinistra giusta.
  struct Case { int left, middle, right; };
  const Case cases[] = {{8, 0, 1}, {4, 0, 1}, {8, 0, 9}, {4, 0, 0}, {4, 1, 9}};
  for (const Case& c : cases) {
    engine::GameState state = clocks_ready();
    set(state, "clock_left", c.left);
    set(state, "clock_middle", c.middle);
    set(state, "clock_right", (c.right + 1) % 12);
    Reader press(state, "station_clock_right", turn(1, kBack));
    TEST_ASSERT_EQUAL(0, flag(state, "memory_2"));
  }
}

void test_right_clocks_give_the_drawing_and_the_second_seal() {
  fake::clear_save();
  engine::GameState state;
  set(state, "seen_station_arrival");
  game::StoryRoom room(scenes, state, synth);
  enter(room);

  const auto order = cards("SPB");
  room.run("station_clockkeeper");
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, order.data(), static_cast<int>(order.size()), "station_cards"));
  TEST_ASSERT_EQUAL(1, flag(state, "station_cards_done"));
  for (int t = 0; t < 10; ++t) tick();
  snapshot(room, "station_clocks_before");

  const auto right = turn(3, kBack);
  room.run("station_clock_right");
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, right.data(), static_cast<int>(right.size()), "station_clock_turn"));
  TEST_ASSERT_EQUAL(9, counter(state, "clock_right"));
  TEST_ASSERT_EQUAL(0, flag(state, "memory_2"));

  const auto left = turn(4, kForward, {kKeep, kYes});
  room.run("station_clock_left");
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, left.data(), static_cast<int>(left.size())));
  TEST_ASSERT_EQUAL(1, flag(state, "memory_2"));
  TEST_ASSERT_EQUAL(1, flag(state, "cat_drawing"));
  TEST_ASSERT_EQUAL(0, flag(state, "saw_heart"));
  TEST_ASSERT_EQUAL(1, flag(state, "kiss_2"));
  TEST_ASSERT_EQUAL(0, counter(state, "clock_errors"));
  for (int t = 0; t < 100; ++t) tick();
  snapshot(room, "station_clocks_after");

  engine::GameState saved;
  engine::SavePoint where;
  TEST_ASSERT_TRUE(engine::load_game(saved, where));
  TEST_ASSERT_EQUAL(1, flag(saved, "memory_2"));

  engine::GameState fresh = clocks_ready();
  set(fresh, "clock_right", 9);
  Reader solve(fresh, "station_clock_left", turn(4, kForward, {kKeep, kYes}));
  TEST_ASSERT_TRUE(solve.said("gli orologi sono d'accordo"));
  TEST_ASSERT_TRUE(solve.said("Il tempo è un'opinione soggettiva."));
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
  // E gli orologi non si girano più.
  TEST_ASSERT_TRUE(Reader(fresh, "station_clock_right").menus.empty());
  TEST_ASSERT_TRUE(Reader(fresh, "station_clock_right").said("ADESSO"));
}

void test_clock_positions_survive_save_and_load() {
  fake::clear_save();
  engine::GameState state = clocks_ready();
  {
    game::StoryRoom room(scenes, state, synth);
    enter(room);
    const auto right = turn(2, kBack);
    room.run("station_clock_right");
    TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, right.data(), static_cast<int>(right.size())));
    const auto left = turn(3, kForward);
    room.run("station_clock_left");
    TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, left.data(), static_cast<int>(left.size())));
  }
  engine::GameState saved;
  engine::SavePoint where;
  TEST_ASSERT_TRUE(engine::load_game(saved, where));
  TEST_ASSERT_EQUAL_STRING("STATION", where.room);
  TEST_ASSERT_EQUAL(10, counter(saved, "clock_right"));
  TEST_ASSERT_EQUAL(3, counter(saved, "clock_left"));
  TEST_ASSERT_EQUAL(1, flag(saved, "station_cards_done"));
  TEST_ASSERT_EQUAL(0, flag(saved, "memory_2"));

  // Si riparte da dove si era rimasti: mancano un passo a destra e uno a sinistra.
  game::StoryRoom restarted(scenes, saved, synth);
  TEST_ASSERT_TRUE(restarted.start_in(where.room, where.spawn));
  scenes.start(&restarted);
  const auto right = turn(1, kBack);
  restarted.run("station_clock_right");
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(restarted, right.data(), static_cast<int>(right.size())));
  const auto left = turn(1, kForward, {kLook, kNotNow});
  restarted.run("station_clock_left");
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(restarted, left.data(), static_cast<int>(left.size())));
  TEST_ASSERT_EQUAL(1, flag(saved, "memory_2"));
  TEST_ASSERT_EQUAL(1, flag(saved, "saw_heart"));
}

void test_bia_helps_with_the_clocks_in_two_steps() {
  engine::GameState state = clocks_ready();
  set(state, "bia_met_station");
  const int help = 0, bye = 2;
  Reader first(state, "station_bia", {help, bye});
  TEST_ASSERT_TRUE(first.said("Quello di mezzo non mente"));
  TEST_ASSERT_FALSE(first.said("Le 25 non esistono"));
  TEST_ASSERT_EQUAL(1, flag(state, "heard_clock_hint"));
  // Il secondo livello resta anche in una conversazione nuova.
  Reader second(state, "station_bia", {help, bye});
  TEST_ASSERT_TRUE(second.said("Conta i treni delle schede"));
  TEST_ASSERT_TRUE(second.said("nel verso opposto, del doppio"));
  TEST_ASSERT_TRUE(second.said("dopo dodici si ricomincia"));
  TEST_ASSERT_FALSE(second.said("quattro ore"));
  TEST_ASSERT_FALSE(second.said("avanti di otto"));
  TEST_ASSERT_FALSE(second.said("Quello di mezzo non mente"));
}

void test_the_middle_clock_has_a_blue_diamond() {
  engine::GameState state;
  Reader first(state, "station_clock_middle");
  TEST_ASSERT_TRUE(first.said("17:11"));
  TEST_ASSERT_FALSE(first.said("diamante"));
  Reader again(state, "station_clock_middle");
  TEST_ASSERT_TRUE(again.said("17:11"));
  TEST_ASSERT_TRUE(again.said("piccolo diamante blu"));
  TEST_ASSERT_TRUE(again.said("Pokémon leggendario"));
}

void test_looking_closer_shows_the_heart() {
  engine::GameState state;
  set(state, "seen_station_arrival");
  set(state, "station_cards_done");
  set(state, "clock_right", 9);
  Reader look(state, "station_clock_left", turn(4, kForward, {kLook, kNotNow}));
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
  TEST_ASSERT_TRUE(met.said("Hai aperto un banco al mercatino?"));
  TEST_ASSERT_EQUAL_STRING("AIUTO|I MAC VECCHI?|CIAO", met.menus[0].c_str());
  TEST_ASSERT_TRUE(met.said("È un \"non chiedere\"."));
  TEST_ASSERT_TRUE(met.said("È finta, quindi non bagna."));
  TEST_ASSERT_EQUAL(1, flag(state, "bia_met_station"));

  Reader order(state, "station_clockkeeper", cards("SPB"));
  set(state, "ex_station_clock_right");
  set(state, "clock_right", 9);
  Reader clocks(state, "station_clock_left", turn(4, kForward, {kKeep, kNotNow}));
  TEST_ASSERT_EQUAL(1, flag(state, "memory_2"));
  TEST_ASSERT_EQUAL(0, flag(state, "kiss_2"));

  Reader later(state, "station_bia", {help, 2, kNotNow});
  TEST_ASSERT_FALSE(later.said("Hai aperto un banco al mercatino"));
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
  TEST_ASSERT_TRUE(first.said("io partirei dalla pioggia"));
  TEST_ASSERT_TRUE(first.said("Quindi la pioggia è seconda."));

  Reader later(state, "station_bia", {help, bye});
  TEST_ASSERT_TRUE(later.said("io partirei dalla pioggia"));
  TEST_ASSERT_FALSE(later.said("Quindi la pioggia è seconda."));

  set(state, "clock_errors", 4);
  Reader stuck(state, "station_bia", {help, bye});
  TEST_ASSERT_FALSE(stuck.said("io partirei dalla pioggia"));
  TEST_ASSERT_TRUE(stuck.said("Quindi la pioggia è seconda."));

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
      {"station_bench", 80, 130, Facing::Left},          {"station_lost_property", 112, 245, Facing::Left},
      {"station_puddle", 112, 280, Facing::Left},        {"station_table", 240, 222, Facing::Down},
      {"station_weather_terminal", 368, 118, Facing::Right}, {"station_ticket_machine", 368, 150, Facing::Right},
      {"station_vending", 368, 182, Facing::Right},      {"station_shop_window", 308, 256, Facing::Right},
      {"station_clockkeeper", 240, 172, Facing::Up},     {"station_bia", 432, 220, Facing::Down},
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

  // Bia sta sul pavimento accanto al banco e compare dopo la scena d'arrivo.
  for (int arrived = 0; arrived < 2; ++arrived) {
    engine::GameState state;
    set(state, "seen_station_arrival", arrived);
    game::StoryRoom room(scenes, state, synth);
    enter(room);
    room.player().place(432, 220);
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
  RUN_TEST(test_wrong_order_counts_and_help_appears_after_two);
  RUN_TEST(test_only_one_order_of_the_cards_works);
  RUN_TEST(test_right_order_opens_the_clocks_but_not_the_seal);
  RUN_TEST(test_clocks_stay_still_until_the_cards_are_done);
  RUN_TEST(test_clocks_turn_both_ways_and_wrap_around);
  RUN_TEST(test_clock_words_match_the_drawn_hands);
  RUN_TEST(test_only_the_agreed_time_solves_the_clocks);
  RUN_TEST(test_tempting_wrong_answers_do_not_solve);
  RUN_TEST(test_right_clocks_give_the_drawing_and_the_second_seal);
  RUN_TEST(test_clock_positions_survive_save_and_load);
  RUN_TEST(test_bia_helps_with_the_clocks_in_two_steps);
  RUN_TEST(test_the_middle_clock_has_a_blue_diamond);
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
