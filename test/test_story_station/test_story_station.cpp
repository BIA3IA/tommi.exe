#include <unity.h>

#include <algorithm>
#include <cstdlib>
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
// Con le schede fatte e il sigillo ancora da prendere: CARICA GLI OROLOGI / GLI OROLOGI? / …
// Menu delle schede: METTILE IN FILA / RILEGGI / (CHIEDI AIUTO A BIA) / LASCIA STARE
constexpr int kCards = 0, kLineUp = 0, kReread = 1, kHelp = 2, kWind = 0;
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

// Soluzione degli orologi: sinistra 5 scatti avanti (le due), mezzo fermo, destra 4 avanti (le otto).
constexpr int kLeftSteps = 5, kRightSteps = 4;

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

engine::GameState clocks_set(int left, int middle, int right) {
  engine::GameState state = clocks_ready();
  set(state, "clock_left", left);
  set(state, "clock_middle", middle);
  set(state, "clock_right", right);
  return state;
}

// Scatti in avanti dalla partenza perché l'orologio segni `hour` (0 = dodici).
int steps_to(int clock, int hour) {
  for (int steps = 0; steps < 12; ++steps) {
    if (game::StationEffects::clock_hour(clock, steps) == hour) return steps;
  }
  TEST_FAIL_MESSAGE("ora irraggiungibile");
  return -1;
}

std::string joined(const std::vector<std::string>& lines) {
  std::string out;
  for (const auto& line : lines) out += line + "\n";
  return out;
}

// Le parole di un numero, intere: "due" sì, "dentro" no. Gli aiuti non devono contenerne.
bool names_a_value(const std::vector<std::string>& lines) {
  static const char* words[] = {"due", "tre", "quattro", "cinque", "sei", "sette", "otto", "nove",
                                "dieci", "undici", "dodici", "tredici", "quattordici", "venti",
                                "prima", "seconda", "terza", "ultima", "primo", "secondo", "terzo"};
  for (const auto& line : lines) {
    std::string word;
    for (std::size_t i = 0; i <= line.size(); ++i) {
      const char c = i < line.size() ? line[i] : ' ';
      if (c >= '0' && c <= '9') return true;
      if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) {
        word += static_cast<char>(c | 0x20);
        continue;
      }
      for (const char* w : words) {
        if (word == w) return true;
      }
      word.clear();
    }
  }
  return false;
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
  TEST_ASSERT_TRUE(reread.said("L'acqua se l'è preso tutto."));
  TEST_ASSERT_TRUE(reread.said("Tanto il tempo ce l'ho."));
  TEST_ASSERT_EQUAL(1, counter(state, "clock_errors"));

  Reader second(state, "station_clockkeeper", cards("SPD"));
  TEST_ASSERT_EQUAL(2, counter(state, "clock_errors"));
  TEST_ASSERT_EQUAL(0, flag(state, "station_cards_done"));

  Reader third(state, "station_clockkeeper", cards("PSB", {kCards, kHelp, kHelp, kLineUp}));
  TEST_ASSERT_EQUAL_STRING("METTILE IN FILA|RILEGGI|CHIEDI AIUTO A BIA|LASCIA STARE", third.menus[1].c_str());
  TEST_ASSERT_TRUE(third.said("cercherei in giro quando pioveva"));
  TEST_ASSERT_TRUE(third.said("la pioggia andava nell'altro posto"));
  TEST_ASSERT_EQUAL(3, counter(state, "clock_errors"));

  // Il primo aiuto, in una conversazione nuova, torna a essere quello vago.
  Reader fourth(state, "station_clockkeeper", cards("BPS", {kCards, kHelp, kLineUp}));
  TEST_ASSERT_TRUE(fourth.said("cercherei in giro quando pioveva"));
  TEST_ASSERT_FALSE(fourth.said("la pioggia andava nell'altro posto"));
  TEST_ASSERT_EQUAL(4, counter(state, "clock_errors"));

  // Da 4 errori il primo aiuto è già quello sul metodo.
  Reader fifth(state, "station_clockkeeper", {kCards, kHelp, 3});
  TEST_ASSERT_FALSE(fifth.said("cercherei in giro quando pioveva"));
  TEST_ASSERT_TRUE(fifth.said("la pioggia andava nell'altro posto"));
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
  TEST_ASSERT_TRUE(solve.said("quanto uno corre, tanto l'altro resta indietro"));
  TEST_ASSERT_TRUE(solve.said("io guardavo per terra"));
  TEST_ASSERT_FALSE(solve.said("DUE GATTINI"));
  // Le regole dicono chi sbaglia e come, mai di quanto.
  std::vector<std::string> rules_only(solve.lines.end() - 6, solve.lines.end());
  TEST_ASSERT_TRUE(rules_only[0].find("Uno ricorda") != std::string::npos);
  TEST_ASSERT_FALSE(names_a_value({rules_only.begin() + 3, rules_only.end()}));

  // Le schede spariscono dal menu: al loro posto si caricano gli orologi.
  Reader rules(state, "station_clockkeeper", {1, 3, 1});
  TEST_ASSERT_EQUAL_STRING("CARICA GLI OROLOGI|GLI OROLOGI?|LA PIOGGIA?|ALTRO…", rules.menus[0].c_str());
  TEST_ASSERT_TRUE(rules.said("Quello che ricorda si è fermato nel momento giusto."));
  TEST_ASSERT_EQUAL(0, flag(state, "memory_2"));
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

// Tutte le 1728 posizioni, caricate dal Clockkeeper: una sola scioglie il tempo, e ogni
// configurazione sbagliata riceve le stesse identiche parole (nessun indizio su chi sbaglia).
void test_only_the_agreed_time_solves_the_clocks() {
  int solved = 0;
  std::string wrong_words;
  for (int l = 0; l < 12; ++l) {
    for (int m = 0; m < 12; ++m) {
      for (int r = 0; r < 12; ++r) {
        engine::GameState state = clocks_set(l, m, r);
        const bool expected = l == kLeftSteps && m == 0 && r == kRightSteps;
        Reader wind(state, "station_clockkeeper",
                    expected ? std::vector<int>{kWind, kKeep, kYes} : std::vector<int>{kWind});
        TEST_ASSERT_EQUAL(expected, flag(state, "memory_2"));
        solved += flag(state, "memory_2");
        if (expected) continue;
        TEST_ASSERT_EQUAL(1, counter(state, "clock_errors"));
        // Le lancette restano dove sono: si riprova da lì.
        TEST_ASSERT_EQUAL(l, counter(state, "clock_left"));
        TEST_ASSERT_EQUAL(r, counter(state, "clock_right"));
        if (wrong_words.empty()) wrong_words = joined(wind.lines);
        TEST_ASSERT_EQUAL_STRING(wrong_words.c_str(), joined(wind.lines).c_str());
      }
    }
  }
  TEST_ASSERT_EQUAL(1, solved);
  TEST_ASSERT_TRUE(wrong_words.find("Il tempo non è d'accordo.") != std::string::npos);
  TEST_ASSERT_TRUE(wrong_words.find("segnano") == std::string::npos);
  TEST_ASSERT_EQUAL_STRING("2:5:8", (std::to_string(game::StationEffects::clock_hour(0, kLeftSteps)) + ":" +
                                     std::to_string(game::StationEffects::clock_hour(1, 0)) + ":" +
                                     std::to_string(game::StationEffects::clock_hour(2, kRightSteps))).c_str());
}

// Le tre regole, sulle ore del quadrante: insieme danno una sola configurazione, togliendone
// una qualsiasi ne restano 12. Ricorda: il mezzo è sull'ora vera. Riflesso: la destra è quella
// della pozzanghera. Dispetti: sinistra e destra simmetriche intorno al mezzo.
void test_each_clock_rule_is_needed() {
  const int truth = game::StationEffects::clock_hour(1, 0);
  const int puddle = game::StationEffects::kPuddleHour;
  auto count = [&](bool remembers, bool reflection, bool spite) {
    int n = 0;
    for (int l = 0; l < 12; ++l) {
      for (int m = 0; m < 12; ++m) {
        for (int r = 0; r < 12; ++r) {
          if (remembers && m != truth) continue;
          if (reflection && r != puddle) continue;
          if (spite && (l + r) % 12 != (2 * m) % 12) continue;
          ++n;
        }
      }
    }
    return n;
  };
  TEST_ASSERT_EQUAL(1, count(true, true, true));
  TEST_ASSERT_EQUAL(12, count(false, true, true));
  TEST_ASSERT_EQUAL(12, count(true, false, true));
  TEST_ASSERT_EQUAL(12, count(true, true, false));
  // E l'unica configurazione è proprio quella che lo script accetta.
  TEST_ASSERT_EQUAL(kLeftSteps, steps_to(0, (2 * truth - puddle + 12) % 12));
  TEST_ASSERT_EQUAL(kRightSteps, steps_to(2, puddle));
}

void test_tempting_wrong_answers_do_not_solve() {
  // Ore sul quadrante (sinistra, mezzo, destra): la soluzione vecchia, tutti d'accordo sulle cinque
  // (Zurigo ha la stessa ora di Milano), il riflesso letto senza raddrizzarlo, il riflesso girato
  // sinistra-destra invece che sopra-sotto, solo la destra giusta, e il mezzo spostato.
  struct Case { int left, middle, right; };
  const Case cases[] = {{1, 5, 1}, {5, 5, 5}, {0, 5, 10}, {8, 5, 2}, {9, 5, 8}, {8, 5, 8}, {2, 6, 8}};
  for (const Case& c : cases) {
    engine::GameState state = clocks_set(steps_to(0, c.left), steps_to(1, c.middle), steps_to(2, c.right));
    Reader wind(state, "station_clockkeeper", {kWind});
    TEST_ASSERT_EQUAL(0, flag(state, "memory_2"));
    TEST_ASSERT_TRUE(wind.said("Il tempo non è d'accordo."));
  }
}

// Girare le lancette non controlla niente: anche arrivando sulla soluzione si sente solo l'ora.
void test_turning_never_tells_if_a_clock_is_right() {
  engine::GameState state = clocks_set(kLeftSteps, 0, kRightSteps - 1);
  Reader onto(state, "station_clock_right", turn(1, kForward));
  TEST_ASSERT_EQUAL(kRightSteps, counter(state, "clock_right"));
  TEST_ASSERT_EQUAL(0, flag(state, "memory_2"));
  Reader past(state, "station_clock_right", turn(1, kForward));
  TEST_ASSERT_EQUAL(0, flag(state, "memory_2"));
  // Le due visite differiscono solo nell'ora letta.
  TEST_ASSERT_EQUAL(onto.lines.size(), past.lines.size());
  for (std::size_t i = 0; i < onto.lines.size(); ++i) {
    if (onto.lines[i] == past.lines[i]) continue;
    TEST_ASSERT_TRUE_MESSAGE(onto.lines[i].find("segnano") != std::string::npos, onto.lines[i].c_str());
    TEST_ASSERT_TRUE_MESSAGE(past.lines[i].find("segnano") != std::string::npos, past.lines[i].c_str());
  }
  TEST_ASSERT_EQUAL(0, counter(state, "clock_errors"));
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

  const auto right = turn(kRightSteps, kForward);
  room.run("station_clock_right");
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, right.data(), static_cast<int>(right.size()), "station_clock_turn"));
  TEST_ASSERT_EQUAL(kRightSteps, counter(state, "clock_right"));
  TEST_ASSERT_EQUAL(0, flag(state, "memory_2"));

  const auto left = turn(kLeftSteps, kForward);
  room.run("station_clock_left");
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, left.data(), static_cast<int>(left.size())));
  TEST_ASSERT_EQUAL(0, flag(state, "memory_2"));
  for (int t = 0; t < 10; ++t) tick();
  snapshot(room, "station_clocks_set");

  const int wind[] = {kWind, kKeep, kYes};
  room.run("station_clockkeeper");
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, wind, 3));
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

  engine::GameState fresh = clocks_set(kLeftSteps, 0, kRightSteps);
  Reader solve(fresh, "station_clockkeeper", {kWind, kKeep, kYes});
  TEST_ASSERT_TRUE(solve.said("gli orologi sono d'accordo"));
  TEST_ASSERT_TRUE(solve.said("Le due e undici. Le cinque e undici. Le otto e undici."));
  TEST_ASSERT_TRUE(solve.said("Il tempo è un'opinione soggettiva."));
  TEST_ASSERT_EQUAL_STRING("TIENILO|GUARDA MEGLIO", solve.menus[1].c_str());
  TEST_ASSERT_EQUAL_STRING("SÌ|NON ORA", solve.menus[2].c_str());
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
    const int wind = kWind;
    room.run("station_clockkeeper");
    TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, &wind, 1));
    TEST_ASSERT_EQUAL(1, counter(state, "clock_errors"));
  }
  engine::GameState saved;
  engine::SavePoint where;
  TEST_ASSERT_TRUE(engine::load_game(saved, where));
  TEST_ASSERT_EQUAL_STRING("STATION", where.room);
  TEST_ASSERT_EQUAL(10, counter(saved, "clock_right"));
  TEST_ASSERT_EQUAL(3, counter(saved, "clock_left"));
  TEST_ASSERT_EQUAL(1, flag(saved, "station_cards_done"));
  TEST_ASSERT_EQUAL(0, flag(saved, "memory_2"));

  // Si riparte da dove si era rimasti: a destra si va avanti di sei, a sinistra di due.
  game::StoryRoom restarted(scenes, saved, synth);
  TEST_ASSERT_TRUE(restarted.start_in(where.room, where.spawn));
  scenes.start(&restarted);
  const auto right = turn(6, kForward);
  restarted.run("station_clock_right");
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(restarted, right.data(), static_cast<int>(right.size())));
  const auto left = turn(2, kForward);
  restarted.run("station_clock_left");
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(restarted, left.data(), static_cast<int>(left.size())));
  TEST_ASSERT_EQUAL(0, flag(saved, "memory_2"));
  const int wind[] = {kWind, kLook, kNotNow};
  restarted.run("station_clockkeeper");
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(restarted, wind, 3));
  TEST_ASSERT_EQUAL(1, flag(saved, "memory_2"));
  TEST_ASSERT_EQUAL(1, flag(saved, "saw_heart"));
}

void test_bia_helps_with_the_clocks_in_two_steps() {
  engine::GameState state = clocks_ready();
  set(state, "bia_met_station");
  const int help = 0, bye = 2;
  // Primo livello: dove guardare.
  Reader first(state, "station_bia", {help, bye});
  TEST_ASSERT_TRUE(first.said("Sotto gli orologi"));
  TEST_ASSERT_FALSE(first.said("testa in giù"));
  TEST_ASSERT_EQUAL(1, flag(state, "heard_clock_hint"));
  // Il secondo livello, il metodo, resta anche in una conversazione nuova.
  Reader second(state, "station_bia", {help, bye});
  TEST_ASSERT_TRUE(second.said("testa in giù"));
  TEST_ASSERT_TRUE(second.said("ZÜRICH sta in mezzo"));
  TEST_ASSERT_FALSE(second.said("Sotto gli orologi"));
  // Nessuno dei due nomina un'ora o un numero di scatti.
  const std::vector<std::string> hints[] = {{first.lines.begin(), first.lines.end() - 2},
                                            {second.lines.begin(), second.lines.end() - 2}};
  for (const auto& lines : hints) {
    TEST_ASSERT_FALSE_MESSAGE(lines.empty(), "aiuto vuoto");
    TEST_ASSERT_FALSE_MESSAGE(names_a_value(lines), joined(lines).c_str());
  }
}

// Le regole delle schede, come le legge chi gioca: tre retri e l'orario sul terzo palo (la pioggia
// è arrivata fradicia, quindi con un treno sotto la pioggia). Tutte insieme lasciano una fila sola,
// e nessuna è superflua: senza l'orario i retri ne lasciano due.
void test_card_rules_need_the_timetable_and_have_one_answer() {
  engine::GameState state;
  set(state, "seen_station_arrival");
  constexpr int kLeaveCards = 2;
  Reader cards_text(state, "station_clockkeeper", {kCards, kLeaveCards});
  TEST_ASSERT_TRUE(cards_text.said("la stazione se lo ricorda"));
  TEST_ASSERT_TRUE(cards_text.said("ARRIVATO DOPO STUDYQUEST."));
  TEST_ASSERT_TRUE(cards_text.said("TRA ME E IL DISEGNO DEL GATTO, ALMENO UNA SCHEDA."));
  TEST_ASSERT_TRUE(cards_text.said("TRA ME E LA PIOGGIA, ALMENO UNA SCHEDA."));
  TEST_ASSERT_TRUE(cards_text.said("arrivata fradicia"));
  TEST_ASSERT_FALSE(cards_text.said("NÉ PER PRIMA"));
  Reader timetable(state, "station_timetable");
  TEST_ASSERT_TRUE(timetable.said("Sole. Pioggia. Pioggia. Sole."));

  using Rule = bool (*)(const std::string&);
  static const Rule rules[] = {
      [](const std::string& o) { return o.find('S') < o.find('B'); },
      [](const std::string& o) { return std::abs(int(o.find('S')) - int(o.find('D'))) >= 2; },
      [](const std::string& o) { return std::abs(int(o.find('D')) - int(o.find('P'))) >= 2; },
      [](const std::string& o) { return o.find('P') == 1 || o.find('P') == 2; },
  };
  for (int skip = -1; skip < 4; ++skip) {
    int count = 0;
    std::string winner, order = "BDPS";
    do {
      bool ok = true;
      for (int r = 0; r < 4; ++r) ok = ok && (r == skip || rules[r](order));
      if (ok) { ++count; winner = order; }
    } while (std::next_permutation(order.begin(), order.end()));
    if (skip < 0) {
      TEST_ASSERT_EQUAL(1, count);
      TEST_ASSERT_EQUAL_STRING("SPBD", winner.c_str());
    } else {
      TEST_ASSERT_GREATER_THAN(1, count);
    }
  }
}

void test_card_hints_never_name_a_place() {
  engine::GameState state;
  set(state, "seen_station_arrival");
  set(state, "clock_errors", 2);
  Reader help(state, "station_clockkeeper", {kCards, kHelp, kHelp, 3});
  std::vector<std::string> bia;
  for (const auto& line : help.lines) {
    if (line.find("pioggia") != std::string::npos || line.find("retri") != std::string::npos) bia.push_back(line);
  }
  TEST_ASSERT_GREATER_OR_EQUAL(3, bia.size());
  TEST_ASSERT_FALSE_MESSAGE(names_a_value({bia.end() - 3, bia.end()}), joined(bia).c_str());
}

// Il riflesso nella pozzanghera, raddrizzato, è l'orologio di destra della soluzione; quello di
// sinistra gli fa il dispetto opposto intorno a quello di mezzo.
void test_the_puddle_remembers_the_right_clock() {
  TEST_ASSERT_EQUAL(game::StationEffects::kPuddleHour, game::StationEffects::clock_hour(2, kRightSteps));
  const int left = game::StationEffects::clock_hour(0, kLeftSteps);
  const int middle = game::StationEffects::clock_hour(1, 0);
  TEST_ASSERT_EQUAL((2 * middle) % 12, (left + game::StationEffects::kPuddleHour) % 12);
  // Tutte e tre le lancette vanno spostate o confermate: nessuna parte già giusta, tranne il mezzo.
  TEST_ASSERT_NOT_EQUAL(0, kLeftSteps);
  TEST_ASSERT_NOT_EQUAL(0, kRightSteps);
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
  set(state, "clock_right", kRightSteps);
  set(state, "clock_left", kLeftSteps);
  Reader look(state, "station_clockkeeper", {kWind, kLook, kNotNow});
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
  set(state, "clock_right", kRightSteps);
  Reader clocks(state, "station_clock_left", turn(kLeftSteps, kForward));
  Reader wind(state, "station_clockkeeper", {kWind, kKeep, kNotNow});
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
  TEST_ASSERT_TRUE(first.said("cercherei in giro quando pioveva"));
  TEST_ASSERT_TRUE(first.said("la pioggia andava nell'altro posto"));

  Reader later(state, "station_bia", {help, bye});
  TEST_ASSERT_TRUE(later.said("cercherei in giro quando pioveva"));
  TEST_ASSERT_FALSE(later.said("la pioggia andava nell'altro posto"));

  set(state, "clock_errors", 4);
  Reader stuck(state, "station_bia", {help, bye});
  TEST_ASSERT_FALSE(stuck.said("cercherei in giro quando pioveva"));
  TEST_ASSERT_TRUE(stuck.said("la pioggia andava nell'altro posto"));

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
    const char* marks = nullptr;  // flag che solo quello script accende: i cartelli si sovrappongono agli orologi
  };
  const Spot spots[] = {
      {"station_signs (MILANO)", 80, 110, Facing::Up, "ex_station_signs"},
      {"station_signs (ZÜRICH)", 208, 110, Facing::Up, "ex_station_signs"},
      {"station_signs (MILANO 2)", 336, 110, Facing::Up, "ex_station_signs"},
      {"station_clock_left", 112, 110, Facing::Up},
      {"station_clock_middle", 240, 110, Facing::Up, "ex_station_clock_middle"},
      {"station_clock_right", 368, 110, Facing::Up, "ex_station_clock_right"},
      {"station_bench", 80, 130, Facing::Left},          {"station_lost_property", 112, 245, Facing::Left},
      {"station_puddle", 112, 280, Facing::Left},        {"station_table", 240, 222, Facing::Down},
      {"station_weather_terminal", 368, 118, Facing::Right}, {"station_ticket_machine", 368, 150, Facing::Right},
      {"station_vending", 368, 182, Facing::Right},      {"station_shop_window", 300, 224, Facing::Right},
      {"station_clockkeeper", 240, 172, Facing::Up},     {"station_bia", 310, 280, Facing::Right},
      {"cat", 210, 250, Facing::Left},             {"station_timetable", 304, 110, Facing::Up},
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
    if (!s.marks) continue;
    TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, nullptr, 0));
    TEST_ASSERT_EQUAL_MESSAGE(1, flag(state, s.marks), s.what);
  }

  // Bia sta sul pavimento davanti al banco e compare dopo la scena d'arrivo.
  for (int arrived = 0; arrived < 2; ++arrived) {
    engine::GameState state;
    set(state, "seen_station_arrival", arrived);
    game::StoryRoom room(scenes, state, synth);
    enter(room);
    room.player().place(310, 280);
    room.player().face(Facing::Right);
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
  RUN_TEST(test_each_clock_rule_is_needed);
  RUN_TEST(test_tempting_wrong_answers_do_not_solve);
  RUN_TEST(test_turning_never_tells_if_a_clock_is_right);
  RUN_TEST(test_right_clocks_give_the_drawing_and_the_second_seal);
  RUN_TEST(test_clock_positions_survive_save_and_load);
  RUN_TEST(test_bia_helps_with_the_clocks_in_two_steps);
  RUN_TEST(test_card_rules_need_the_timetable_and_have_one_answer);
  RUN_TEST(test_card_hints_never_name_a_place);
  RUN_TEST(test_the_puddle_remembers_the_right_clock);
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
