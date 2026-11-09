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

// O02, il registro: RICOSTRUISCI, poi un soggetto per monitor; CHIEDI AIUTO A BIA da 2 errori.
constexpr int kRebuild = 0, kTommi = 0, kBia = 1, kNayru = 2, kCat = 3;
constexpr const char* kMenu = "RICOSTRUISCI|LASCIA STARE";
constexpr const char* kMenuHelp = "RICOSTRUISCI|CHIEDI AIUTO A BIA|LASCIA STARE";
constexpr const char* kNames = "TOMMI|BIA|NAYRU|IL GATTO";
const std::vector<int> kRight = {kRebuild, kTommi, kNayru, kCat};
// La trappola dell'arrivo ("UTENTE TOMMI: VERIFICATO. IDENTITÀ: INCOMPLETA."): Tommi anche al monitor 3.
const std::vector<int> kTrap = {kRebuild, kTommi, kNayru, kTommi};
constexpr const char* kHint1 = "Le frasi le hai lette. Le parti nere, le hai guardate?";
constexpr const char* kHint2 = "Ogni quadratino nero è una lettera. Contali, monitor per monitor.";

std::vector<int> with(std::vector<int> answers, const std::vector<int>& more) {
  answers.insert(answers.end(), more.begin(), more.end());
  return answers;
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

  Reader first(state, "observer_monitors", kTrap);
  TEST_ASSERT_EQUAL_STRING(kMenu, first.menus[0].c_str());
  for (int m = 1; m <= 3; ++m) TEST_ASSERT_EQUAL_STRING(kNames, first.menus[m].c_str());
  TEST_ASSERT_TRUE(first.said("UTENTE [█████] — VERIFICATO ALL'AVVIO."));
  TEST_ASSERT_TRUE(first.said("SOGGETTO: []."));
  TEST_ASSERT_TRUE(first.said("REGISTRO INCOERENTE."));
  TEST_ASSERT_EQUAL(1, counter(state, "observer_errors"));
  TEST_ASSERT_EQUAL(0, flag(state, "observer_bad_registry"));

  Reader second(state, "observer_monitors", {kRebuild, kBia, kNayru, kCat});
  TEST_ASSERT_EQUAL_STRING(kMenu, second.menus[0].c_str());
  TEST_ASSERT_EQUAL(2, counter(state, "observer_errors"));
  TEST_ASSERT_EQUAL(0, flag(state, "memory_3"));

  const int help = 1;
  Reader third(state, "observer_monitors", with({help, help}, {kRebuild, kTommi, kTommi, kCat}));
  TEST_ASSERT_EQUAL_STRING(kMenuHelp, third.menus[0].c_str());
  TEST_ASSERT_TRUE(third.said(kHint1));
  TEST_ASSERT_TRUE(third.said(kHint2));
  TEST_ASSERT_EQUAL(3, counter(state, "observer_errors"));

  Reader fourth(state, "observer_monitors", with({help}, kTrap));
  TEST_ASSERT_TRUE(fourth.said(kHint1));
  TEST_ASSERT_FALSE(fourth.said(kHint2));
  TEST_ASSERT_EQUAL(4, counter(state, "observer_errors"));

  // Da 4 errori il primo aiuto è già quello sul metodo.
  Reader fifth(state, "observer_monitors", {help, 2});
  TEST_ASSERT_FALSE(fifth.said(kHint1));
  TEST_ASSERT_TRUE(fifth.said(kHint2));
  TEST_ASSERT_EQUAL(4, counter(state, "observer_errors"));
  TEST_ASSERT_EQUAL(0, flag(state, "memory_3"));
}

// 4 × 4 × 4 risposte, una sola giusta; le sbagliate finiscono tutte con le stesse battute.
void test_only_one_registry_out_of_64_and_no_hint_which_monitor_failed() {
  std::vector<std::string> wrong_lines;
  int right = 0;
  for (int a = 0; a < 4; ++a) {
    for (int b = 0; b < 4; ++b) {
      for (int c = 0; c < 4; ++c) {
        engine::GameState state;
        set(state, "seen_observer_arrival");
        set(state, "observer_mana");
        const bool solves = a == kTommi && b == kNayru && c == kCat;
        Reader r(state, "observer_monitors", solves ? with({kRebuild, a, b, c}, {1}) : std::vector<int>{kRebuild, a, b, c});
        TEST_ASSERT_EQUAL(solves, flag(state, "memory_3"));
        if (solves) {
          ++right;
          continue;
        }
        TEST_ASSERT_EQUAL(1, counter(state, "observer_errors"));
        if (wrong_lines.empty()) wrong_lines = r.lines;
        TEST_ASSERT_EQUAL(wrong_lines.size(), r.lines.size());
        for (std::size_t i = 0; i < r.lines.size(); ++i) TEST_ASSERT_EQUAL_STRING(wrong_lines[i].c_str(), r.lines[i].c_str());
      }
    }
  }
  TEST_ASSERT_EQUAL(1, right);
}

void test_registry_hints_point_to_the_method_never_to_a_name() {
  engine::GameState state;
  set(state, "seen_observer_arrival");
  set(state, "observer_mana");
  set(state, "bia_met_observer");
  const int help = 0, bye = 2;
  Reader hints(state, "observer_bia", {help, help, bye});
  TEST_ASSERT_TRUE(hints.said(kHint1));
  TEST_ASSERT_TRUE(hints.said(kHint2));
  for (const auto& line : hints.lines) {
    for (const char* answer : {"TOMMI", "Tommi", "NAYRU", "GATTO", "gatto", "SENZA NOME"}) {
      TEST_ASSERT_TRUE_MESSAGE(line.find(answer) == std::string::npos, line.c_str());
    }
  }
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

  const std::vector<int> answers = with(kRight, {0});
  room.run("observer_monitors");
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, answers.data(), static_cast<int>(answers.size()), "observer_puzzle"));
  TEST_ASSERT_EQUAL(1, flag(state, "memory_3"));
  TEST_ASSERT_EQUAL(1, flag(state, "kiss_3"));
  TEST_ASSERT_EQUAL(0, counter(state, "observer_errors"));

  engine::GameState fresh;
  set(fresh, "seen_observer_arrival");
  set(fresh, "observer_mana");
  const int not_now = 1;
  Reader solve(fresh, "observer_monitors", with(kRight, {not_now}));
  TEST_ASSERT_TRUE(solve.said("SOGGETTO: ENTITÀ SENZA NOME."));
  TEST_ASSERT_TRUE(solve.said("REGISTRO RICOSTRUITO. CONTRADDIZIONE RISOLTA."));
  TEST_ASSERT_TRUE(solve.said("Non dovevi accorgertene."));
  TEST_ASSERT_TRUE(solve.said("funny how that works huh."));
  TEST_ASSERT_TRUE(solve.said("FRAMMENTO DI MEMORIA: VERITÀ"));
  TEST_ASSERT_EQUAL_STRING("SÌ|NON ORA", solve.menus[4].c_str());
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
      {"observer_static", "ex_observer_static", "NON ██████.", "KIND ██."},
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
      {"observer_eye", 150, 84, Facing::Right},       {"observer_monitors", 280, 172, Facing::Up},
      {"observer_static", 80, 88, Facing::Up},        {"observer_pirate", 368, 88, Facing::Up},
      {"observer_cables", 48, 170, Facing::Left},     {"observer_log_terminal", 430, 182, Facing::Right},
      {"observer_npc", 336, 150, Facing::Up},         {"observer_bia", 296, 214, Facing::Up},
      {"cat", 436, 130, Facing::Up},                  {"observer_apples", 80, 244, Facing::Down},
      {"observer_monitors", 190, 172, Facing::Up},    {"observer_nayru", 48, 250, Facing::Left},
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

// La griglia del mana: quarti di giro dalla partenza per le otto piastrelle bagnate della soluzione.
// L'unicità è provata a forza bruta fuori dai test (STORIA §6): qui si controllano i casi chiave.
struct PipeTurns {
  const char* name;
  int turns;
};
constexpr PipeTurns kPipeSolution[] = {
    {"0_2", 2}, {"0_3", 2}, {"1_1", 2}, {"1_2", 3}, {"1_3", 2}, {"2_0", 2}, {"2_1", 3}, {"3_1", 2},
};
// Le piastrelle asciutte: girarle non cambia niente, né in meglio né in peggio.
constexpr const char* kDryPipes[] = {"0_1", "1_0", "2_2", "2_3", "3_2", "3_3"};
constexpr const char* kPipeHint1 = "Boh. Prima di girare a caso, guarda gli armadi. Leggi gli adesivi di NAYRU.";
constexpr const char* kPipeHint2 = "Segui il mana a mente, da NAYRU. Ogni T apre un ramo: deve finire in un tappo.";

std::string pipe_label(const char* name) { return std::string("observer_pipe_") + name; }
std::string pipe_counter(const char* name) { return std::string("pipe_") + name; }

void turn(engine::GameState& state, const char* name, int times) {
  for (int i = 0; i < times; ++i) Reader(state, pipe_label(name).c_str());
}

void solve_pipes(engine::GameState& state) {
  for (const PipeTurns& p : kPipeSolution) turn(state, p.name, p.turns);
}

game::ObserverEffects pipes_of(const engine::GameState& state) {
  game::ObserverEffects effects;
  effects.reset(false, false);
  effects.set_pipes(state);
  return effects;
}

bool any_lit(const game::ObserverEffects& e) {
  for (int r = 0; r < 4; ++r) {
    for (int c = 0; c < 4; ++c) if (e.pipe_lit(r, c)) return true;
  }
  return false;
}

void test_pipes_start_scrambled_and_the_solution_lets_the_mana_flow() {
  engine::GameState state;
  set(state, "seen_observer_arrival");
  game::ObserverEffects start = pipes_of(state);
  TEST_ASSERT_FALSE(start.mana_flowing());
  TEST_ASSERT_FALSE_MESSAGE(any_lit(start), "nessuna spia prima della soluzione");

  // La prima piastrella toccata spiega le regole e gira comunque.
  Reader first(state, "observer_pipe_0_2");
  TEST_ASSERT_TRUE(first.said("Anche il mana, wireless. Ovviamente."));
  TEST_ASSERT_TRUE(first.said("Dove passa, niente perdite: ogni tubo bagnato deve finire in un altro tubo."));
  TEST_ASSERT_TRUE(first.said("Le piastrelle asciutte non contano. Possono guardare dove vogliono."));
  TEST_ASSERT_EQUAL(1, counter(state, "pipe_0_2"));
  Reader second(state, "observer_pipe_0_2");
  TEST_ASSERT_EQUAL(0, second.lines.size());
  TEST_ASSERT_EQUAL(2, counter(state, "pipe_0_2"));

  for (const PipeTurns& p : kPipeSolution) {
    if (std::strcmp(p.name, "0_2") != 0) turn(state, p.name, p.turns);
  }
  TEST_ASSERT_EQUAL(1, flag(state, "observer_mana"));
  TEST_ASSERT_EQUAL_MESSAGE(0, flag(state, "memory_3"), "la griglia da sola non basta");
  game::ObserverEffects solved = pipes_of(state);
  TEST_ASSERT_TRUE(solved.mana_flowing());
  // Nove piastrelle bagnate, quante i lampi; il bollino rosso (2,3) resta asciutto.
  int wet = 0;
  for (int r = 0; r < 4; ++r) {
    for (int c = 0; c < 4; ++c) wet += solved.pipe_lit(r, c);
  }
  TEST_ASSERT_EQUAL(game::ObserverEffects::kReach, wet);
  TEST_ASSERT_FALSE(solved.pipe_lit(2, 3));
  TEST_ASSERT_TRUE(solved.pipe_lit(3, 0));

  // A griglia chiusa le piastrelle non girano più.
  Reader locked(state, "observer_pipe_2_2");
  TEST_ASSERT_TRUE(locked.said("Le piastrelle non girano più."));
  TEST_ASSERT_EQUAL(0, counter(state, "pipe_2_2"));
}

void test_the_bolted_tile_never_turns_and_explains_the_marks() {
  engine::GameState state;
  set(state, "ex_observer_pipes");
  for (int i = 0; i < 3; ++i) {
    Reader bolted(state, "observer_pipe_3_0");
    TEST_ASSERT_TRUE(bolted.said("bollino blu, come la targhetta di NAYRU."));
  }
  TEST_ASSERT_EQUAL(0, counter(state, "pipe_3_0"));
  // Anche un contatore sporco (salvataggi vecchi) non la gira.
  engine::GameState dirty;
  set(dirty, "pipe_3_0", 2);
  TEST_ASSERT_EQUAL(pipes_of(engine::GameState()).pipe_openings(3, 0), pipes_of(dirty).pipe_openings(3, 0));
}

void test_the_last_turn_plays_the_mana_scene_once() {
  engine::GameState state;
  set(state, "seen_observer_arrival");
  set(state, "ex_observer_pipes");
  for (const PipeTurns& p : kPipeSolution) turn(state, p.name, p.turns - (std::strcmp(p.name, "3_1") == 0));
  TEST_ASSERT_EQUAL(0, flag(state, "observer_mana"));
  Reader last(state, "observer_pipe_3_1");
  TEST_ASSERT_TRUE(last.said("ALIMENTAZIONE: STABILE."));
  TEST_ASSERT_EQUAL(1, flag(state, "observer_mana"));
}

// Un quarto di giro in più su una qualsiasi piastrella bagnata rompe tutto, e senza spie.
void test_every_single_turn_away_from_the_solution_leaks_without_feedback() {
  engine::GameState solved;
  for (const PipeTurns& p : kPipeSolution) set(solved, pipe_counter(p.name).c_str(), p.turns);
  TEST_ASSERT_TRUE(pipes_of(solved).mana_flowing());
  for (const PipeTurns& p : kPipeSolution) {
    for (int extra = 1; extra < 4; ++extra) {
      engine::GameState state = solved;
      set(state, pipe_counter(p.name).c_str(), (p.turns + extra) % 4);
      const game::ObserverEffects e = pipes_of(state);
      TEST_ASSERT_FALSE_MESSAGE(e.mana_flowing(), p.name);
      TEST_ASSERT_FALSE_MESSAGE(any_lit(e), p.name);
      // Anche la storia è d'accordo: il giro che porta qui non accende niente.
      engine::GameState story = state;
      set(story, "ex_observer_pipes");
      set(story, pipe_counter(p.name).c_str(), (p.turns + extra + 3) % 4);
      turn(story, p.name, 1);
      TEST_ASSERT_EQUAL_MESSAGE(0, flag(story, "observer_mana"), p.name);
    }
  }
}

// Le asciutte non contano: con la rete giusta il mana scorre comunque siano girate.
void test_dry_tiles_can_point_anywhere() {
  for (const char* dry : kDryPipes) {
    for (int turns = 0; turns < 4; ++turns) {
      engine::GameState state;
      for (const PipeTurns& p : kPipeSolution) set(state, pipe_counter(p.name).c_str(), p.turns);
      set(state, pipe_counter(dry).c_str(), turns);
      TEST_ASSERT_TRUE_MESSAGE(pipes_of(state).mana_flowing(), dry);
    }
  }
}

// Due reti esca della prova (STORIA §6): senza perdite, ma una passa da DIN e l'altra è troppo lunga.
void test_leak_free_decoys_are_rejected_by_the_mark_and_by_the_blinks() {
  struct Decoy {
    const char* why;
    std::vector<std::pair<const char*, int>> turns;
  };
  const Decoy decoys[] = {
      {"nove piastrelle, ma bagna il bollino rosso",
       {{"0_3", 2}, {"1_1", 2}, {"1_2", 1}, {"1_3", 2}, {"2_0", 2}, {"2_1", 0}, {"2_2", 2}, {"2_3", 0}}},
      {"lontana da DIN, ma dieci piastrelle",
       {{"0_3", 2}, {"1_1", 2}, {"1_2", 1}, {"1_3", 2}, {"2_0", 2}, {"2_1", 0}, {"2_2", 1}, {"3_1", 3}, {"3_2", 3}}},
  };
  for (const Decoy& d : decoys) {
    engine::GameState state;
    set(state, "ex_observer_pipes");
    for (const auto& [name, turns] : d.turns) turn(state, name, turns);
    TEST_ASSERT_FALSE_MESSAGE(pipes_of(state).mana_flowing(), d.why);
    TEST_ASSERT_FALSE_MESSAGE(any_lit(pipes_of(state)), d.why);
    TEST_ASSERT_EQUAL_MESSAGE(0, flag(state, "observer_mana"), d.why);
  }
}

void test_pipe_turns_wrap_around() {
  engine::GameState state;
  set(state, "ex_observer_pipes");
  for (int i = 0; i < 4; ++i) Reader(state, "observer_pipe_1_1");
  TEST_ASSERT_EQUAL(0, counter(state, "pipe_1_1"));
  Reader(state, "observer_pipe_1_1");
  TEST_ASSERT_EQUAL(1, counter(state, "pipe_1_1"));
}

void test_pipes_survive_save_and_load_mid_puzzle() {
  fake::clear_save();
  engine::GameState state;
  set(state, "seen_observer_arrival");
  game::StoryRoom room(scenes, state, synth);
  enter(room);
  turn(state, "0_2", 2);
  turn(state, "1_1", 1);
  turn(state, "2_3", 3);
  // Ogni giro salva da solo: si chiude il gioco subito dopo.
  TEST_ASSERT_TRUE(room.run("observer_pipe_3_1"));
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, nullptr, 0));

  engine::GameState restored;
  engine::SavePoint where;
  TEST_ASSERT_TRUE(engine::load_game(restored, where));
  TEST_ASSERT_EQUAL_STRING("OBSERVER", where.room);
  for (const char* name : {"pipe_0_2", "pipe_1_1", "pipe_2_3", "pipe_3_1"}) {
    TEST_ASSERT_EQUAL_MESSAGE(counter(state, name), counter(restored, name), name);
  }
  TEST_ASSERT_EQUAL(2, counter(restored, "pipe_0_2"));
  TEST_ASSERT_EQUAL(1, counter(restored, "pipe_3_1"));
  TEST_ASSERT_EQUAL(1, flag(restored, "ex_observer_pipes"));
  game::ObserverEffects before = pipes_of(state), after = pipes_of(restored);
  for (int r = 0; r < 4; ++r) {
    for (int c = 0; c < 4; ++c) TEST_ASSERT_EQUAL(before.pipe_openings(r, c), after.pipe_openings(r, c));
  }

  // Si riprende e si finisce dal punto salvato.
  for (const PipeTurns& p : kPipeSolution) {
    const int done = counter(restored, pipe_counter(p.name).c_str());
    turn(restored, p.name, (p.turns - done + 4) % 4);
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
  Reader lit(state, "observer_monitors", with(kRight, {1}));
  TEST_ASSERT_EQUAL_STRING(kMenu, lit.menus[0].c_str());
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

  // Gli aiuti dicono dove guardare e come ragionare, mai quali piastrelle né come girarle.
  for (const Reader* r : {&first, &second}) {
    for (const auto& line : r->lines) {
      for (const char* spoiler : {"destra", "sinistra", "alto", "basso", "giù", "riga", "colonna", "nove", "9",
                                  "DIN", "rosso"}) {
        TEST_ASSERT_TRUE_MESSAGE(line.find(spoiler) == std::string::npos, line.c_str());
      }
    }
  }

  // Con il mana acceso l'aiuto torna a essere quello dei monitor.
  set(restored, "observer_mana");
  Reader monitors(restored, "observer_bia", {help, bye});
  TEST_ASSERT_TRUE(monitors.said(kHint1));
  TEST_ASSERT_FALSE(monitors.said(kPipeHint2));
}

void test_pirate_and_nayru_have_a_second_reading() {
  engine::GameState state;
  Reader pirate(state, "observer_pirate");
  TEST_ASSERT_TRUE(pirate.said("Al posto della faccia, niente."));
  Reader pirate_again(state, "observer_pirate");
  TEST_ASSERT_TRUE(pirate_again.said("mondo distorto"));
  Reader nayru(state, "observer_nayru");
  TEST_ASSERT_TRUE(nayru.said("Tre armadi server. Targhette: NAYRU, FARORE, DIN."));
  TEST_ASSERT_TRUE(nayru.said("Le altre due sono in ferie."));
  for (const char* old_name : {"DINE", "FARRA", "HYLO"}) TEST_ASSERT_FALSE(nayru.said(old_name));
  // Gli adesivi danno le regole, mai i dati: quanti lampi e quale bollino si scoprono guardando.
  TEST_ASSERT_TRUE(nayru.said("UN LAMPO PER OGNI PIASTRELLA BAGNATA. LA PRIMA CONTA."));
  TEST_ASSERT_TRUE(nayru.said("OGNI DEA HA I SUOI TUBI."));
  Reader nayru_again(state, "observer_nayru");
  TEST_ASSERT_TRUE(nayru_again.said("Mi ricorda qualcuno."));
  TEST_ASSERT_TRUE(nayru_again.said("OGNI DEA HA I SUOI TUBI."));
  for (int k = 1; k <= 4; ++k) {
    const std::string label = "repeat_observer_nayru_" + std::to_string(k);
    TEST_ASSERT_TRUE_MESSAGE(Reader(state, label.c_str()).said("UN LAMPO PER OGNI PIASTRELLA BAGNATA."), label.c_str());
  }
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
  RUN_TEST(test_only_one_registry_out_of_64_and_no_hint_which_monitor_failed);
  RUN_TEST(test_registry_hints_point_to_the_method_never_to_a_name);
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
  RUN_TEST(test_the_bolted_tile_never_turns_and_explains_the_marks);
  RUN_TEST(test_the_last_turn_plays_the_mana_scene_once);
  RUN_TEST(test_every_single_turn_away_from_the_solution_leaks_without_feedback);
  RUN_TEST(test_dry_tiles_can_point_anywhere);
  RUN_TEST(test_leak_free_decoys_are_rejected_by_the_mark_and_by_the_blinks);
  RUN_TEST(test_pipe_turns_wrap_around);
  RUN_TEST(test_pipes_survive_save_and_load_mid_puzzle);
  RUN_TEST(test_monitors_stay_dark_until_the_mana_flows);
  RUN_TEST(test_bia_has_two_pipe_hints_that_survive_a_reload);
  RUN_TEST(test_pirate_and_nayru_have_a_second_reading);
  RUN_TEST(test_pipe_grid_snapshots);
  return UNITY_END();
}
