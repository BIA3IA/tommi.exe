#include <unity.h>

#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include "../support/story_harness.h"
#include "engine/save.h"
#include "engine/script_vm.h"
#include "game/observer_effects.h"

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

// Legge uno script senza stanza né grafica, come in test_story_library; in più ricorda il LED.
class Reader : public engine::ScriptHost {
 public:
  std::vector<std::string> lines;
  std::vector<std::string> menus;
  std::vector<uint32_t> leds;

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
  void led(uint8_t r, uint8_t g, uint8_t b) override { leds.push_back((r << 16) | (g << 8) | b); }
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
  room.start_in("OBSERVER", "from_hub");
  scenes.start(&room);
}

void hold(uint8_t buttons) {
  fake::set_buttons(buttons);
  for (int ms = 0; ms < 33; ++ms) input.poll(++now);
  input.update();
  scenes.update(input);
}

// O-PUZZLE: le tre frasi, poi CHIEDI AIUTO A BIA dopo 2 errori
constexpr int kRecognized = 0, kTommiIncomplete = 1, kSomeoneIncomplete = 2, kHelp = 3;
constexpr const char* kPuzzle = "Tommi è stato riconosciuto all'avvio.|L'identità di Tommi è incompleta.|Un'identità è incompleta.";
constexpr const char* kHint1 = "Ma ha mai detto di CHI è l'identità incompleta?";
constexpr const char* kHint2 = "Quale frase ci mette il tuo nome lo stesso?";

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
  snapshot(room, "observer_arrival");
  const int trust = 0;
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, &trust, 1, "observer_accusation"));
  TEST_ASSERT_EQUAL(1, flag(state, "seen_observer_arrival"));
  snapshot(room, "observer_room");

  Reader again(state, "observer_arrival");
  TEST_ASSERT_EQUAL(0, again.lines.size());

  // Rientrando il trigger non riparte.
  game::StoryRoom back(scenes, state, synth);
  enter(back);
  tick();
  TEST_ASSERT_FALSE(back.script_running());
}

void test_accusation_trust_and_doubt() {
  engine::GameState trusting;
  Reader trust(trusting, "observer_arrival", {0});
  TEST_ASSERT_EQUAL_STRING("FIDATI DI BIA|DUBITA DI BIA", trust.menus[0].c_str());
  TEST_ASSERT_TRUE(trust.said("BENVENUTO, UTENTE."));
  TEST_ASSERT_TRUE(trust.said("LEI CONOSCE L'ORIGINE DI QUESTO SISTEMA."));
  TEST_ASSERT_TRUE(trust.said("Grazie, amore."));
  TEST_ASSERT_FALSE(trust.said("Non posso dirtelo ancora."));
  TEST_ASSERT_EQUAL(1, flag(trusting, "trusted_bia"));
  TEST_ASSERT_EQUAL(1, flag(trusting, "seen_observer_arrival"));

  engine::GameState doubting;
  set(doubting, "trusted_bia");
  Reader doubt(doubting, "observer_arrival", {1});
  TEST_ASSERT_TRUE(doubt.said("Non posso dirtelo ancora."));
  TEST_ASSERT_TRUE(doubt.said("...Dice la verità."));
  TEST_ASSERT_FALSE(doubt.said("Che schifo."));
  TEST_ASSERT_EQUAL(0, flag(doubting, "trusted_bia"));
  TEST_ASSERT_EQUAL(1, flag(doubting, "seen_observer_arrival"));
}

void test_characters_before_the_arrival_play_it_first() {
  for (const char* label : {"observer_bia", "observer_npc", "observer_monitors"}) {
    engine::GameState state;
    Reader talk(state, label, {0});
    TEST_ASSERT_TRUE_MESSAGE(talk.said("BENVENUTO, UTENTE."), label);
    TEST_ASSERT_EQUAL_MESSAGE(1, talk.menus.size(), label);
    TEST_ASSERT_EQUAL_MESSAGE(0, flag(state, "bia_met_observer"), label);
  }
}

void test_wrong_answers_count_and_help_appears_after_two() {
  engine::GameState state;
  set(state, "seen_observer_arrival");
  set(state, "observer_mana");

  Reader first(state, "observer_monitors", {kRecognized});
  TEST_ASSERT_EQUAL_STRING(kPuzzle, first.menus[0].c_str());
  TEST_ASSERT_TRUE(first.said("SOGGETTO: [NASCOSTO]."));
  TEST_ASSERT_TRUE(first.said("Quale affermazione non è mai stata fatta davvero?"));
  TEST_ASSERT_TRUE(first.said("NON DIMOSTRATO."));
  TEST_ASSERT_EQUAL(1, counter(state, "observer_errors"));

  Reader second(state, "observer_monitors", {kSomeoneIncomplete});
  TEST_ASSERT_EQUAL_STRING(kPuzzle, second.menus[0].c_str());
  TEST_ASSERT_EQUAL(2, counter(state, "observer_errors"));
  TEST_ASSERT_EQUAL(0, flag(state, "memory_3"));

  Reader third(state, "observer_monitors", {kHelp, kHelp, kRecognized});
  TEST_ASSERT_EQUAL_STRING((std::string(kPuzzle) + "|CHIEDI AIUTO A BIA").c_str(), third.menus[0].c_str());
  TEST_ASSERT_TRUE(third.said(kHint1));
  TEST_ASSERT_TRUE(third.said(kHint2));
  TEST_ASSERT_EQUAL(3, counter(state, "observer_errors"));

  Reader fourth(state, "observer_monitors", {kHelp, kSomeoneIncomplete});
  TEST_ASSERT_TRUE(fourth.said(kHint1));
  TEST_ASSERT_FALSE(fourth.said(kHint2));
  TEST_ASSERT_EQUAL(4, counter(state, "observer_errors"));

  // Da 4 errori il primo aiuto è già quello esplicito.
  Reader fifth(state, "observer_monitors", {kHelp, kRecognized});
  TEST_ASSERT_FALSE(fifth.said(kHint1));
  TEST_ASSERT_TRUE(fifth.said(kHint2));
  TEST_ASSERT_EQUAL(0, flag(state, "memory_3"));
}

void test_bia_help_follows_the_errors() {
  engine::GameState state;
  set(state, "seen_observer_arrival");
  set(state, "observer_mana");
  const int help = 0, intruder = 1, bye = 2;

  Reader met(state, "observer_bia", {help, help, intruder, bye});
  TEST_ASSERT_TRUE(met.said("Quella è la SUA sedia."));
  TEST_ASSERT_TRUE(met.said("L'ENTITÀ NON AUTORIZZATA STA GIRANDO."));
  TEST_ASSERT_EQUAL_STRING("AIUTO|SEI UN'INTRUSA?|CIAO", met.menus[0].c_str());
  TEST_ASSERT_TRUE(met.said(kHint1));
  TEST_ASSERT_TRUE(met.said(kHint2));
  TEST_ASSERT_TRUE(met.said("Abbastanza da sistemare i cuscini."));
  TEST_ASSERT_TRUE(met.said("Io giro ancora un po'."));
  TEST_ASSERT_EQUAL(1, flag(state, "bia_met_observer"));

  Reader later(state, "observer_bia", {help, bye});
  TEST_ASSERT_FALSE(later.said("SUA sedia"));
  TEST_ASSERT_TRUE(later.said(kHint1));
  TEST_ASSERT_FALSE(later.said(kHint2));

  set(state, "observer_errors", 4);
  Reader stuck(state, "observer_bia", {help, bye});
  TEST_ASSERT_FALSE(stuck.said(kHint1));
  TEST_ASSERT_TRUE(stuck.said(kHint2));
}

void test_right_answer_reveals_the_subject_and_gives_the_fragment() {
  engine::GameState state;
  set(state, "seen_observer_arrival");
  set(state, "observer_mana");
  game::StoryRoom room(scenes, state, synth);
  enter(room);

  const int answers[] = {kTommiIncomplete, 0};
  room.run("observer_monitors");
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, answers, 2, "observer_puzzle"));
  TEST_ASSERT_EQUAL(1, flag(state, "memory_3"));
  TEST_ASSERT_EQUAL(1, flag(state, "kiss_3"));
  TEST_ASSERT_EQUAL(0, counter(state, "observer_errors"));

  engine::GameState fresh;
  set(fresh, "seen_observer_arrival");
  set(fresh, "observer_mana");
  const int not_now = 1;
  Reader solve(fresh, "observer_monitors", {kTommiIncomplete, not_now});
  TEST_ASSERT_TRUE(solve.said("SOGGETTO: ENTITÀ SENZA NOME."));
  TEST_ASSERT_TRUE(solve.said("CONTRADDIZIONE RISOLTA."));
  TEST_ASSERT_TRUE(solve.said("Non dovevi accorgertene."));
  TEST_ASSERT_TRUE(solve.said("funny how that works huh."));
  TEST_ASSERT_TRUE(solve.said("FRAMMENTO DI MEMORIA: VERITÀ"));
  TEST_ASSERT_EQUAL_STRING("SÌ|NON ORA", solve.menus[1].c_str());
  TEST_ASSERT_EQUAL(1, flag(fresh, "memory_3"));
  TEST_ASSERT_EQUAL(0, flag(fresh, "kiss_3"));
  // Rosso alla rivelazione, spento dopo.
  TEST_ASSERT_EQUAL(2, solve.leds.size());
  TEST_ASSERT_EQUAL_HEX32(0xFF0000, solve.leds[0]);
  TEST_ASSERT_EQUAL_HEX32(0x000000, solve.leds[1]);

  // Dopo la soluzione i monitor mostrano solo il soggetto, senza enigma.
  Reader again(fresh, "observer_monitors");
  TEST_ASSERT_EQUAL(0, again.menus.size());
  TEST_ASSERT_TRUE(again.said("ENTITÀ SENZA NOME"));
}

void test_postponed_kiss_comes_back_in_bia_menu() {
  engine::GameState state;
  set(state, "seen_observer_arrival");
  set(state, "bia_met_observer");
  set(state, "memory_3");
  const int help = 0, kiss = 2, yes = 0, not_now = 1;

  Reader help_done(state, "observer_bia", {help, 3});
  TEST_ASSERT_EQUAL_STRING("AIUTO|SEI UN'INTRUSA?|BACINO?|CIAO", help_done.menus[0].c_str());
  TEST_ASSERT_TRUE(help_done.said("Hai già fatto. Tommi nota le cose."));

  Reader later(state, "observer_bia", {kiss, not_now});
  TEST_ASSERT_TRUE(later.said("Ti sei meritato un bacino."));
  TEST_ASSERT_EQUAL(0, flag(state, "kiss_3"));

  Reader accept(state, "observer_bia", {kiss, yes});
  TEST_ASSERT_TRUE(accept.said("Adesso è una meccanica di gioco?"));
  TEST_ASSERT_EQUAL(1, flag(state, "kiss_3"));

  Reader after(state, "observer_bia", {2});
  TEST_ASSERT_EQUAL_STRING("AIUTO|SEI UN'INTRUSA?|CIAO", after.menus[0].c_str());
}

void test_observer_menu_changes_after_memory_3() {
  engine::GameState state;
  set(state, "seen_observer_arrival");
  const int who = 0, why = 1, bye = 2;
  Reader before(state, "observer_npc", {who, why, bye});
  TEST_ASSERT_EQUAL_STRING("CHI SEI?|PERCHÉ ACCUSI BIA?|CIAO", before.menus[0].c_str());
  TEST_ASSERT_TRUE(before.said("ALCUNI DI NOI CE L'HANNO."));
  TEST_ASSERT_TRUE(before.said("NON È CONSENTITO."));
  TEST_ASSERT_TRUE(before.said("L'OSSERVAZIONE CONTINUA."));

  set(state, "memory_3");
  Reader after(state, "observer_npc", {who, bye});
  TEST_ASSERT_FALSE(after.said("IO OSSERVO."));
  TEST_ASSERT_TRUE(after.said("ASPETTAVA UN UTENTE CHE RESTA."));
}

void test_access_log_opens_only_after_memory_3() {
  engine::GameState state;
  set(state, "seen_observer_arrival");
  Reader off(state, "observer_log_terminal");
  TEST_ASSERT_EQUAL(0, off.menus.size());
  TEST_ASSERT_FALSE(off.said("REGISTRO ACCESSI"));

  set(state, "memory_3");
  const char* wrong[] = {"", "QUELLA È UN'ALTRA ENTITÀ.", "LEI È MOLTO VISIBILE.", "Offesa."};
  for (int answer = 1; answer <= 3; ++answer) {
    Reader log(state, "observer_log_terminal", {answer});
    TEST_ASSERT_EQUAL_STRING("VIOLA|NERA|INVISIBILE|BEIGE", log.menus[0].c_str());
    TEST_ASSERT_TRUE(log.said(wrong[answer]));
    TEST_ASSERT_EQUAL(0, flag(state, "read_access_log"));
  }

  Reader purple(state, "observer_log_terminal", {0});
  TEST_ASSERT_TRUE(purple.said("PRIMO ACCESSO: PRIMA DELL'AVVIO."));
  TEST_ASSERT_TRUE(purple.said("\"magari la prossima volta.\""));
  TEST_ASSERT_TRUE(purple.said("Questo no."));
  TEST_ASSERT_EQUAL(1, flag(state, "read_access_log"));

  Reader reread(state, "observer_log_terminal");
  TEST_ASSERT_EQUAL(0, reread.menus.size());
  TEST_ASSERT_TRUE(reread.said("PRIMO ACCESSO: PRIMA DELL'AVVIO."));
  TEST_ASSERT_FALSE(reread.said("I log mentono."));
}

// §6 O01: la scelta su Bia cambia il tono di una sola battuta nel finale.
void test_trusting_bia_changes_one_finale_line() {
  engine::GameState trusted;
  set(trusted, "trusted_bia");
  Reader warm(trusted, "finale_worth", {0, 0});
  TEST_ASSERT_TRUE(warm.said("Grazie per esserti fidato di me, là dentro."));
  TEST_ASSERT_FALSE(warm.said("hai fatto bene a dubitare"));

  engine::GameState doubted;
  Reader cool(doubted, "finale_worth", {0, 0});
  TEST_ASSERT_TRUE(cool.said("E hai fatto bene a dubitare. Un pochino."));
  TEST_ASSERT_FALSE(cool.said("Grazie per esserti fidato"));
  TEST_ASSERT_TRUE(cool.said("Tommi, in realtà volevo farti un regalo."));
}

void test_objects_have_a_second_reading() {
  struct Case {
    const char* label;
    const char* seen;
    const char* first;
    const char* again;
  };
  const Case cases[] = {
      {"observer_eye", "ex_observer_eye", "L'occhio ti segue.", "fessura sottile e verticale"},
      {"observer_static", "ex_observer_static", "NON ████.", "KIND ████."},
      {"observer_cables", "ex_observer_cables", "PROTOCOLLO_HOME_v3_FINALE_DEFINITIVO", "STA FACENDO IL PISOLINO."},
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

void test_cat_talks_and_can_be_petted() {
  engine::GameState state;
  Reader talk(state, "cat_interact_observer", {0});
  TEST_ASSERT_EQUAL_STRING("PARLA|ACCAREZZA", talk.menus[0].c_str());
  TEST_ASSERT_EQUAL(3, talk.lines.size());
  TEST_ASSERT_TRUE(talk.said("Stammi vicino."));

  Reader pet(state, "cat_interact_observer", {1});
  TEST_ASSERT_EQUAL(1, counter(state, "cat_pets"));
}

void test_exit_scene_plays_once_after_memory_3() {
  engine::GameState state;
  set(state, "seen_observer_arrival");
  TEST_ASSERT_EQUAL(0, Reader(state, "observer_exit").lines.size());

  // Prima della soluzione si esce senza scena.
  {
    game::StoryRoom room(scenes, state, synth);
    enter(room);
    for (int t = 0; t < 60 && std::strcmp(room.room()->name, "OBSERVER") == 0; ++t) {
      hold(platform::BTN_UP);
      TEST_ASSERT_FALSE(room.script_running());
    }
    hold(0);
    TEST_ASSERT_EQUAL_STRING("HUB", room.room()->name);
    TEST_ASSERT_EQUAL(0, flag(state, "seen_observer_exit"));
  }

  set(state, "memory_3");
  game::StoryRoom room(scenes, state, synth);
  enter(room);
  for (int t = 0; t < 60 && !room.script_running(); ++t) hold(platform::BTN_UP);
  hold(0);
  TEST_ASSERT_TRUE_MESSAGE(room.script_running(), "il trigger d'uscita non è scattato");
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, nullptr, 0, "observer_exit"));
  TEST_ASSERT_EQUAL(1, flag(state, "seen_observer_exit"));
  TEST_ASSERT_EQUAL_STRING("OBSERVER", room.room()->name);

  for (int t = 0; t < 60 && std::strcmp(room.room()->name, "OBSERVER") == 0; ++t) hold(platform::BTN_UP);
  hold(0);
  TEST_ASSERT_EQUAL_STRING("HUB", room.room()->name);
  TEST_ASSERT_EQUAL(0, Reader(state, "observer_exit").lines.size());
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
      {"observer_eye", 200, 88, Facing::Up},          {"observer_monitors", 240, 150, Facing::Up},
      {"observer_static", 80, 88, Facing::Up},        {"observer_pirate", 368, 88, Facing::Up},
      {"observer_cables", 48, 170, Facing::Left},     {"observer_log_terminal", 430, 182, Facing::Right},
      {"observer_npc", 336, 150, Facing::Up},         {"observer_bia", 296, 214, Facing::Up},
      {"cat", 436, 130, Facing::Up},                  {"observer_apples", 80, 244, Facing::Down},
      {"observer_monitors", 190, 172, Facing::Up},    {"observer_nairu", 48, 250, Facing::Left},
      {"observer_pipe_1_1", 80, 214, Facing::Up},     {"observer_pipe_3_3", 176, 240, Facing::Left},
  };
  for (const Spot& s : spots) {
    engine::GameState state;
    set(state, "seen_observer_arrival");
    game::StoryRoom room(scenes, state, synth);
    enter(room);
    room.player().place(s.x, s.y);
    room.player().face(s.facing);
    tick(platform::BTN_A);
    TEST_ASSERT_TRUE_MESSAGE(room.script_running(), s.what);
  }
}

void test_observer_room_snapshots() {
  engine::GameState state;
  set(state, "seen_observer_arrival");
  game::StoryRoom room(scenes, state, synth);
  enter(room);
  snapshot(room, "observer_open");
  TEST_ASSERT_TRUE(room.run("observer_eye"));
  tick();
  tick(platform::BTN_B);
  TEST_ASSERT_TRUE(room.dialog().is_open());
  snapshot(room, "observer_dialogue");
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, nullptr, 0));
  room.player().place(80, 244);
  room.player().face(engine::Facing::Down);
  snapshot(room, "observer_apples");
  set(state, "memory_3");
  TEST_ASSERT_TRUE(room.start_in("OBSERVER", "from_hub"));
  snapshot(room, "observer_narrowed");
  set(state, "seen_observer_exit");
  TEST_ASSERT_TRUE(room.start_in("OBSERVER", "from_hub"));
  snapshot(room, "observer_closed");
}

void test_apples_are_reachable_and_run_their_script() {
  engine::GameState state;
  set(state, "seen_observer_arrival");
  game::StoryRoom room(scenes, state, synth);
  enter(room);
  for (int i = 0; i < 100 && room.player().y() < 244; ++i) hold(platform::BTN_DOWN);
  for (int i = 0; i < 180 && room.player().x() > 80; ++i) hold(platform::BTN_LEFT);
  hold(0);
  TEST_ASSERT_EQUAL(79, room.player().x());
  TEST_ASSERT_EQUAL(244, room.player().y());
  room.player().face(engine::Facing::Down);
  tick(platform::BTN_A);
  TEST_ASSERT_TRUE(room.script_running());
  tick();
  TEST_ASSERT_TRUE(room.dialog().is_open());
  TEST_ASSERT_EQUAL(1, flag(state, "ex_observer_apples"));
  tick(platform::BTN_B);
  snapshot(room, "observer_apples_dialogue");
  const int yes = 0;
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, &yes, 1));
  engine::GameState fresh;
  Reader first(fresh, "observer_apples", {0});
  TEST_ASSERT_EQUAL_STRING("Un cestino di mele rosse. Lucidissime, quasi troppo.", first.lines[0].c_str());
  Reader again(fresh, "observer_apples");
  TEST_ASSERT_TRUE(again.said("Anche quella che hai mangiato."));
}

// La griglia del mana: quarti di giro dalla partenza per arrivare alla soluzione (unica, vedi STORIA §6).
struct PipeTurns {
  const char* name;
  int turns;
  int period;
};
constexpr PipeTurns kPipeSolution[] = {
    {"0_1", 2, 4}, {"0_2", 1, 2}, {"0_3", 1, 4}, {"1_0", 3, 4}, {"1_1", 2, 4},
    {"1_2", 2, 4}, {"1_3", 1, 4}, {"2_0", 3, 4}, {"2_1", 3, 4}, {"2_2", 3, 4},
    {"2_3", 1, 4}, {"3_0", 1, 4}, {"3_1", 2, 4}, {"3_2", 1, 2}, {"3_3", 3, 4},
};
constexpr const char* kPipeHint1 = "Un tubo che guarda il muro perde. Spesso resta un solo verso possibile.";
constexpr const char* kPipeHint2 = "Quella T non guarda l'occhio: tiene i rami in alto, a destra e a sinistra.";

std::string pipe_label(const PipeTurns& p) { return std::string("observer_pipe_") + p.name; }
std::string pipe_counter(const PipeTurns& p) { return std::string("pipe_") + p.name; }

void turn(engine::GameState& state, const PipeTurns& p, int times) {
  for (int i = 0; i < times; ++i) Reader(state, pipe_label(p).c_str());
}

void solve_pipes(engine::GameState& state) {
  for (const PipeTurns& p : kPipeSolution) turn(state, p, p.turns);
}

game::ObserverEffects pipes_of(const engine::GameState& state) {
  game::ObserverEffects effects;
  effects.reset(false, false);
  effects.set_pipes(state);
  return effects;
}

void test_pipes_start_scrambled_and_the_solution_lets_the_mana_flow() {
  engine::GameState state;
  set(state, "seen_observer_arrival");
  game::ObserverEffects start = pipes_of(state);
  TEST_ASSERT_FALSE(start.mana_flowing());
  TEST_ASSERT_TRUE_MESSAGE(start.pipe_lit(3, 0), "NAIRU entra nella prima piastrella");
  TEST_ASSERT_FALSE(start.pipe_lit(0, 3));

  // La prima piastrella toccata spiega le regole e gira comunque.
  Reader first(state, "observer_pipe_0_1");
  TEST_ASSERT_TRUE(first.said("Anche il mana, wireless. Ovviamente."));
  TEST_ASSERT_TRUE(first.said("Senza perdite. Ogni tubo aperto deve finire in un altro tubo."));
  TEST_ASSERT_EQUAL(1, counter(state, "pipe_0_1"));
  Reader second(state, "observer_pipe_0_1");
  TEST_ASSERT_EQUAL(0, second.lines.size());
  TEST_ASSERT_EQUAL(2, counter(state, "pipe_0_1"));

  for (const PipeTurns& p : kPipeSolution) {
    if (std::strcmp(p.name, "0_1") != 0) turn(state, p, p.turns);
  }
  TEST_ASSERT_EQUAL(1, flag(state, "observer_mana"));
  TEST_ASSERT_EQUAL_MESSAGE(0, flag(state, "memory_3"), "la griglia da sola non basta");
  game::ObserverEffects solved = pipes_of(state);
  TEST_ASSERT_TRUE(solved.mana_flowing());
  for (int r = 0; r < 4; ++r) {
    for (int c = 0; c < 4; ++c) TEST_ASSERT_EQUAL(r != 0 || c != 0, solved.pipe_lit(r, c));
  }

  // A griglia chiusa le piastrelle non girano più.
  Reader locked(state, "observer_pipe_2_2");
  TEST_ASSERT_TRUE(locked.said("Le piastrelle non girano più."));
  TEST_ASSERT_EQUAL(3, counter(state, "pipe_2_2"));
}

void test_the_last_turn_plays_the_mana_scene_once() {
  engine::GameState state;
  set(state, "seen_observer_arrival");
  set(state, "ex_observer_pipes");
  for (const PipeTurns& p : kPipeSolution) turn(state, p, p.turns - (std::strcmp(p.name, "3_3") == 0));
  TEST_ASSERT_EQUAL(0, flag(state, "observer_mana"));
  Reader last(state, "observer_pipe_3_3");
  TEST_ASSERT_TRUE(last.said("ALIMENTAZIONE: STABILE."));
  TEST_ASSERT_EQUAL(1, flag(state, "observer_mana"));
}

// Ogni piastrella ha un solo stato giusto: un quarto di giro in più su una qualsiasi rompe tutto.
// L'unicità sull'intero spazio degli stati è verificata a forza bruta fuori dai test.
void test_every_single_turn_away_from_the_solution_leaks() {
  engine::GameState solved;
  for (const PipeTurns& p : kPipeSolution) set(solved, pipe_counter(p).c_str(), p.turns);
  TEST_ASSERT_TRUE(pipes_of(solved).mana_flowing());
  engine::GameState start;
  TEST_ASSERT_FALSE(pipes_of(start).mana_flowing());
  for (const PipeTurns& p : kPipeSolution) {
    for (int extra = 1; extra < p.period; ++extra) {
      engine::GameState state = solved;
      set(state, pipe_counter(p).c_str(), (p.turns + extra) % p.period);
      TEST_ASSERT_FALSE_MESSAGE(pipes_of(state).mana_flowing(), p.name);
    }
  }
}

void test_pipe_turns_wrap_around() {
  engine::GameState state;
  set(state, "ex_observer_pipes");
  for (int i = 0; i < 4; ++i) Reader(state, "observer_pipe_1_1");
  TEST_ASSERT_EQUAL(0, counter(state, "pipe_1_1"));
  // Un dritto è uguale dopo mezzo giro: torna a zero dopo due.
  for (int i = 0; i < 2; ++i) Reader(state, "observer_pipe_0_2");
  TEST_ASSERT_EQUAL(0, counter(state, "pipe_0_2"));
  Reader(state, "observer_pipe_0_2");
  TEST_ASSERT_EQUAL(1, counter(state, "pipe_0_2"));
}

void test_pipes_survive_save_and_load_mid_puzzle() {
  fake::clear_save();
  engine::GameState state;
  set(state, "seen_observer_arrival");
  game::StoryRoom room(scenes, state, synth);
  enter(room);
  turn(state, kPipeSolution[0], 2);
  turn(state, kPipeSolution[4], 1);
  turn(state, kPipeSolution[14], 3);
  // Ogni giro salva da solo: si chiude il gioco subito dopo.
  TEST_ASSERT_TRUE(room.run("observer_pipe_3_2"));
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, nullptr, 0));

  engine::GameState restored;
  engine::SavePoint where;
  TEST_ASSERT_TRUE(engine::load_game(restored, where));
  TEST_ASSERT_EQUAL_STRING("OBSERVER", where.room);
  for (const char* name : {"pipe_0_1", "pipe_1_1", "pipe_3_3", "pipe_3_2"}) {
    TEST_ASSERT_EQUAL_MESSAGE(counter(state, name), counter(restored, name), name);
  }
  TEST_ASSERT_EQUAL(2, counter(restored, "pipe_0_1"));
  TEST_ASSERT_EQUAL(1, counter(restored, "pipe_3_2"));
  TEST_ASSERT_EQUAL(1, flag(restored, "ex_observer_pipes"));
  game::ObserverEffects before = pipes_of(state), after = pipes_of(restored);
  for (int r = 0; r < 4; ++r) {
    for (int c = 0; c < 4; ++c) {
      TEST_ASSERT_EQUAL(before.pipe_openings(r, c), after.pipe_openings(r, c));
      TEST_ASSERT_EQUAL(before.pipe_lit(r, c), after.pipe_lit(r, c));
    }
  }

  // Si riprende e si finisce dal punto salvato.
  for (const PipeTurns& p : kPipeSolution) {
    const int done = counter(restored, pipe_counter(p).c_str());
    turn(restored, p, (p.turns - done + p.period) % p.period);
  }
  TEST_ASSERT_EQUAL(1, flag(restored, "observer_mana"));
}

void test_monitors_stay_dark_until_the_mana_flows() {
  engine::GameState state;
  set(state, "seen_observer_arrival");
  Reader dark(state, "observer_monitors");
  TEST_ASSERT_EQUAL(0, dark.menus.size());
  TEST_ASSERT_TRUE(dark.said("Prima l'impianto. Poi le domande."));
  TEST_ASSERT_FALSE(dark.said("MONITOR 1"));

  solve_pipes(state);
  TEST_ASSERT_EQUAL(0, flag(state, "memory_3"));
  Reader lit(state, "observer_monitors", {kTommiIncomplete, 1});
  TEST_ASSERT_EQUAL_STRING(kPuzzle, lit.menus[0].c_str());
  TEST_ASSERT_TRUE(lit.said("CONTRADDIZIONE RISOLTA."));
  TEST_ASSERT_EQUAL(1, flag(state, "memory_3"));
}

void test_bia_has_two_pipe_hints_that_survive_a_reload() {
  engine::GameState state;
  set(state, "seen_observer_arrival");
  set(state, "bia_met_observer");
  const int help = 0, bye = 2;
  Reader first(state, "observer_bia", {help, bye});
  TEST_ASSERT_TRUE(first.said(kPipeHint1));
  TEST_ASSERT_FALSE(first.said(kPipeHint2));
  TEST_ASSERT_FALSE(first.said(kHint1));
  TEST_ASSERT_EQUAL(1, flag(state, "heard_observer_pipes_hint"));

  // Il flag vive nel salvataggio: dopo il caricamento si parte dal secondo livello.
  fake::clear_save();
  engine::SavePoint where;
  std::snprintf(where.room, sizeof(where.room), "OBSERVER");
  TEST_ASSERT_TRUE(engine::save_game(state, where));
  engine::GameState restored;
  TEST_ASSERT_TRUE(engine::load_game(restored, where));
  Reader second(restored, "observer_bia", {help, bye});
  TEST_ASSERT_FALSE(second.said(kPipeHint1));
  TEST_ASSERT_TRUE(second.said(kPipeHint2));

  // Con il mana acceso l'aiuto torna a essere quello dei monitor.
  set(restored, "observer_mana");
  Reader monitors(restored, "observer_bia", {help, bye});
  TEST_ASSERT_TRUE(monitors.said(kHint1));
  TEST_ASSERT_FALSE(monitors.said(kPipeHint2));
}

void test_pirate_and_nairu_have_a_second_reading() {
  engine::GameState state;
  Reader pirate(state, "observer_pirate");
  TEST_ASSERT_TRUE(pirate.said("Al posto della faccia, niente."));
  Reader pirate_again(state, "observer_pirate");
  TEST_ASSERT_TRUE(pirate_again.said("mondo distorto"));
  Reader nairu(state, "observer_nairu");
  TEST_ASSERT_TRUE(nairu.said("NAIRU, DINE, FARRA, HYLO."));
  Reader nairu_again(state, "observer_nairu");
  TEST_ASSERT_TRUE(nairu_again.said("Mi ricorda qualcuno."));
}

bool solid_at(const gen::map::Room& map, int x, int y) {
  if (map.solid[(y / 32) * gen::map::kWidth + x / 32]) return true;
  for (int i = 0; i < map.object_count; ++i) {
    const auto& o = map.objects[i];
    if (o.kind == gen::map::Kind::Wall && x >= o.x && x < o.x + o.w && y >= o.y && y < o.y + o.h) return true;
  }
  return false;
}

// Ogni arredo disegnato da observer_effects poggia su caselle non calpestabili.
// Le piastrelle della griglia sono a pavimento per scelta: ci si cammina sopra.
void test_props_are_not_walkable() {
  engine::GameState state;
  set(state, "seen_observer_arrival");
  game::StoryRoom room(scenes, state, synth);
  enter(room);
  struct Prop {
    const char* what;
    int x, y, w, h;
  };
  // Le basi degli arredi; i monitor a muro e lo schermo dell'occhio stanno sulle caselle del muro.
  const Prop props[] = {
      {"scrivania e monitor", 176, 90, 128, 58}, {"sedia", 216, 148, 48, 48},  {"mele", 65, 260, 30, 26},
      {"armadio DINE", 0, 32, 32, 80},          {"armadio FARRA", 448, 32, 32, 80},
      {"armadio NAIRU", 0, 208, 32, 80},        {"armadio HYLO", 448, 208, 32, 80},
      {"terminale", 448, 152, 32, 48},          {"cavi", 0, 64, 32, 128},
      {"monitor a ovest", 32, 30, 96, 34},      {"monitor del pirata", 352, 30, 32, 34},
      {"schermo dell'occhio", 156, 6, 168, 58},
  };
  for (const Prop& p : props) {
    for (int y = p.y; y < p.y + p.h; y += 2) {
      for (int x = p.x; x < p.x + p.w; x += 2) TEST_ASSERT_TRUE_MESSAGE(solid_at(*room.room(), x, y), p.what);
    }
  }
  // Il giocatore che spinge contro le mele o la scrivania non ci sale sopra.
  room.player().place(80, 244);
  for (int i = 0; i < 20; ++i) hold(platform::BTN_DOWN);
  TEST_ASSERT_LESS_OR_EQUAL(256, room.player().y());
  room.player().place(190, 180);
  for (int i = 0; i < 20; ++i) hold(platform::BTN_UP);
  TEST_ASSERT_GREATER_OR_EQUAL(170, room.player().y());
  room.player().place(240, 214);
  for (int i = 0; i < 20; ++i) hold(platform::BTN_UP);
  TEST_ASSERT_GREATER_OR_EQUAL(206, room.player().y());
  hold(0);
}

void test_bia_stands_beside_the_empty_chair() {
  engine::GameState state;
  set(state, "seen_observer_arrival");
  game::StoryRoom room(scenes, state, synth);
  enter(room);
  const engine::Actor* bia = room.find_actor("bia");
  TEST_ASSERT_NOT_NULL(bia);
  // La sedia occupa x 216..264: Bia sta in piedi alla sua destra, davanti alla scrivania.
  TEST_ASSERT_GREATER_OR_EQUAL(264 + 14, bia->x());
  TEST_ASSERT_GREATER_THAN(148, bia->y());
  snapshot(room, "observer_bia_beside_chair");
}

void test_leaving_through_the_door_keeps_tommi_on_screen() {
  engine::GameState state;
  set(state, "seen_observer_arrival");
  game::StoryRoom room(scenes, state, synth);
  enter(room);
  int last_y = room.player().y();
  for (int t = 0; t < 60 && std::strcmp(room.room()->name, "OBSERVER") == 0; ++t) {
    last_y = room.player().y();
    TEST_ASSERT_GREATER_OR_EQUAL_MESSAGE(65, last_y, "la testa di Tommi esce dallo schermo");
    if (last_y < 80) snapshot(room, "observer_door_threshold");
    hold(platform::BTN_UP);
  }
  hold(0);
  TEST_ASSERT_EQUAL_STRING("HUB", room.room()->name);
}

void test_pipe_grid_snapshots() {
  engine::GameState state;
  set(state, "seen_observer_arrival");
  game::StoryRoom room(scenes, state, synth);
  enter(room);
  room.player().place(400, 200);
  tick();
  snapshot(room, "observer_pipes_scrambled");
  set(state, "ex_observer_pipes");
  solve_pipes(state);
  for (int t = 0; t < 20; ++t) tick();
  snapshot(room, "observer_pipes_solved");
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_arrival_plays_when_entering_and_only_once);
  RUN_TEST(test_accusation_trust_and_doubt);
  RUN_TEST(test_characters_before_the_arrival_play_it_first);
  RUN_TEST(test_wrong_answers_count_and_help_appears_after_two);
  RUN_TEST(test_bia_help_follows_the_errors);
  RUN_TEST(test_right_answer_reveals_the_subject_and_gives_the_fragment);
  RUN_TEST(test_postponed_kiss_comes_back_in_bia_menu);
  RUN_TEST(test_observer_menu_changes_after_memory_3);
  RUN_TEST(test_access_log_opens_only_after_memory_3);
  RUN_TEST(test_trusting_bia_changes_one_finale_line);
  RUN_TEST(test_objects_have_a_second_reading);
  RUN_TEST(test_cat_talks_and_can_be_petted);
  RUN_TEST(test_exit_scene_plays_once_after_memory_3);
  RUN_TEST(test_every_object_answers_from_where_you_stand);
  RUN_TEST(test_observer_room_snapshots);
  RUN_TEST(test_apples_are_reachable_and_run_their_script);
  RUN_TEST(test_pipes_start_scrambled_and_the_solution_lets_the_mana_flow);
  RUN_TEST(test_the_last_turn_plays_the_mana_scene_once);
  RUN_TEST(test_every_single_turn_away_from_the_solution_leaks);
  RUN_TEST(test_pipe_turns_wrap_around);
  RUN_TEST(test_pipes_survive_save_and_load_mid_puzzle);
  RUN_TEST(test_monitors_stay_dark_until_the_mana_flows);
  RUN_TEST(test_bia_has_two_pipe_hints_that_survive_a_reload);
  RUN_TEST(test_pirate_and_nairu_have_a_second_reading);
  RUN_TEST(test_props_are_not_walkable);
  RUN_TEST(test_bia_stands_beside_the_empty_chair);
  RUN_TEST(test_leaving_through_the_door_keeps_tommi_on_screen);
  RUN_TEST(test_pipe_grid_snapshots);
  return UNITY_END();
}
