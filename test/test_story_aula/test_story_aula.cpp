#include <unity.h>

#include <algorithm>
#include <cstring>
#include <string>
#include <vector>
#include <utility>

#include "../support/story_harness.h"
#include "engine/save.h"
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


constexpr const char* kOrder[] = {"2L", "2R", "4R", "4L", "1L", "1R", "3R", "3L"};
constexpr const char* kDesks[] = {"1L", "1R", "2L", "2R", "3L", "3R", "4L", "4R"};

void run(game::StoryRoom& room, const char* desk) {
  char label[32];
  std::snprintf(label, sizeof(label), "aula_desk_%s", desk);
  TEST_ASSERT_TRUE(room.run(label));
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, nullptr, 0));
}

void press_desk(game::StoryRoom& room, const char* desk) {
  char label[32];
  std::snprintf(label, sizeof(label), "aula_desk_%s", desk);
  for (int i = 0; i < room.room()->object_count; ++i) {
    const auto& o = room.room()->objects[i];
    if (std::strcmp(o.name, label) != 0) continue;
    room.player().place(o.x + o.w / 2, o.y + o.h + 16);
    room.player().face(engine::Facing::Up);
    tick(platform::BTN_A);
    TEST_ASSERT_TRUE_MESSAGE(room.script_running(), label);
    TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, nullptr, 0));
    return;
  }
  TEST_FAIL_MESSAGE(label);
}

struct World {
  engine::GameState state;
  engine::Synth audio;
  game::StoryRoom room{scenes, state, audio};
  World() {
    set(state, "seen_aula_arrival");
    TEST_ASSERT_TRUE(room.start_in("AULA", "from_hub"));
    scenes.start(&room);
  }
};

void expect_pcs(const engine::GameState& state, bool on) {
  for (const char* desk : kDesks) {
    char flag_name[32];
    std::snprintf(flag_name, sizeof(flag_name), "aula_pc_%s", desk);
    TEST_ASSERT_EQUAL_MESSAGE(on, flag(state, flag_name), flag_name);
  }
}

}  // namespace

void setUp() { input = engine::Input(); fake::clear_save(); }
void tearDown() {}

void test_published_row_and_corridor_rules_have_one_solution() {
  int rows[] = {1, 2, 3, 4};
  int solutions = 0;
  do {
    const auto p1 = std::find(rows, rows + 4, 1) - rows;
    const auto p2 = std::find(rows, rows + 4, 2) - rows;
    if (rows[3] != 3 || p1 != p2 + 2) continue;
    ++solutions;
    int side = 0;
    for (int i = 0; i < 4; ++i) {
      char first[] = {static_cast<char>('0' + rows[i]), side ? 'R' : 'L', '\0'};
      side = 1 - side;
      char second[] = {static_cast<char>('0' + rows[i]), side ? 'R' : 'L', '\0'};
      TEST_ASSERT_EQUAL_STRING(kOrder[2 * i], first);
      TEST_ASSERT_EQUAL_STRING(kOrder[2 * i + 1], second);
    }
  } while (std::next_permutation(rows, rows + 4));
  TEST_ASSERT_EQUAL(1, solutions);
  engine::GameState state;
  Reader slide(state, "aula_projector");
  TEST_ASSERT_TRUE(slide.said("entrambi i PC prima di cambiare fila"));
  TEST_ASSERT_TRUE(slide.said("La terza fila viene dopo tutte le altre"));
  TEST_ASSERT_TRUE(slide.said("Tra la seconda fila e la prima passa esattamente un'altra fila"));
  Reader note(state, "aula_lectern");
  TEST_ASSERT_TRUE(note.said("Inizia dal PC di sinistra"));
  TEST_ASSERT_TRUE(note.said("non attraversare il corridoio"));
  Reader sign(state, "aula_sign");
  TEST_ASSERT_TRUE(sign.said("File numerate dalla cattedra verso l'ingresso"));
}

void test_wrong_pc_resets_lights_but_lit_pc_can_be_read_again() {
  World w;
  run(w.room, "1R");
  TEST_ASSERT_EQUAL(1, counter(w.state, "aula_errors"));
  TEST_ASSERT_EQUAL(0, counter(w.state, "aula_step"));
  expect_pcs(w.state, false);
  run(w.room, "2L");
  TEST_ASSERT_EQUAL(1, counter(w.state, "aula_step"));
  run(w.room, "2L");
  TEST_ASSERT_EQUAL(1, counter(w.state, "aula_step"));
  TEST_ASSERT_EQUAL(1, counter(w.state, "aula_errors"));
  run(w.room, "3R");
  TEST_ASSERT_EQUAL(2, counter(w.state, "aula_errors"));
  TEST_ASSERT_EQUAL(0, counter(w.state, "aula_step"));
  expect_pcs(w.state, false);
  for (const char* desk : kOrder) run(w.room, desk);
  TEST_ASSERT_EQUAL(1, flag(w.state, "aula_sequence_done"));
}

void test_every_unused_wrong_desk_is_rejected_at_every_sequence_step() {
  for (int step = 0; step < 8; ++step) {
    for (const char* wrong : kDesks) {
      bool already_on = false;
      for (int i = 0; i <= step; ++i) already_on |= std::strcmp(wrong, kOrder[i]) == 0;
      if (already_on) continue;
      engine::GameState state;
      set(state, "seen_aula_arrival");
      for (int i = 0; i < step; ++i) {
        char label[32];
        std::snprintf(label, sizeof(label), "aula_desk_%s", kOrder[i]);
        Reader accepted(state, label);
      }
      char label[32];
      std::snprintf(label, sizeof(label), "aula_desk_%s", wrong);
      Reader rejected(state, label);
      TEST_ASSERT_TRUE(rejected.said("PERCORSO INCOERENTE"));
      TEST_ASSERT_EQUAL(1, counter(state, "aula_errors"));
      TEST_ASSERT_EQUAL(0, counter(state, "aula_step"));
      expect_pcs(state, false);
    }
  }
}

void test_actual_desk_interactions_unlock_only_at_the_remembered_place() {
  World w;
  for (const char* desk : kOrder) press_desk(w.room, desk);
  TEST_ASSERT_EQUAL(8, counter(w.state, "aula_step"));
  TEST_ASSERT_EQUAL(1, flag(w.state, "aula_sequence_done"));
  TEST_ASSERT_EQUAL(0, flag(w.state, "memory_aula"));
  expect_pcs(w.state, true);
  snapshot(w.room, "aula_sequence_complete");
  press_desk(w.room, "3L");
  TEST_ASSERT_EQUAL(0, flag(w.state, "memory_aula"));
  press_desk(w.room, "3R");
  TEST_ASSERT_EQUAL(1, flag(w.state, "memory_aula"));
  snapshot(w.room, "aula_memory");
  engine::GameState saved;
  engine::SavePoint where;
  TEST_ASSERT_TRUE(engine::load_game(saved, where));
  TEST_ASSERT_EQUAL(1, flag(saved, "memory_aula"));
  TEST_ASSERT_EQUAL_STRING("AULA", where.room);
  const int before = counter(w.state, "aula_errors");
  press_desk(w.room, "3R");
  TEST_ASSERT_EQUAL(before, counter(w.state, "aula_errors"));
}

void test_partial_sequence_survives_checkpoint_and_reload() {
  World w;
  for (int i = 0; i < 4; ++i) run(w.room, kOrder[i]);
  engine::GameState restored;
  engine::SavePoint where;
  TEST_ASSERT_TRUE(engine::load_game(restored, where));
  TEST_ASSERT_EQUAL(4, counter(restored, "aula_step"));
  game::StoryRoom resumed(scenes, restored, w.audio);
  TEST_ASSERT_TRUE(resumed.start_in(where.room, where.spawn));
  scenes.start(&resumed);
  for (int i = 4; i < 8; ++i) run(resumed, kOrder[i]);
  TEST_ASSERT_EQUAL(1, flag(restored, "aula_sequence_done"));
  run(resumed, "3R");
  TEST_ASSERT_EQUAL(1, flag(restored, "memory_aula"));
}

void test_hints_escalate_on_request_or_four_errors_and_can_restart() {
  World w;
  Reader first(w.state, "bia_aula", {0});
  TEST_ASSERT_TRUE(first.said("Ragiona sulle file prima che sui lati"));
  TEST_ASSERT_FALSE(first.said("Accendi 2L, 2R"));
  Reader second(w.state, "bia_aula", {0});
  TEST_ASSERT_TRUE(second.said("Accendi 2L, 2R"));
  engine::GameState stuck;
  set(stuck, "aula_errors", 4);
  Reader direct(stuck, "bia_aula", {0});
  TEST_ASSERT_TRUE(direct.said("Accendi 2L, 2R"));
  run(w.room, "2L");
  Reader restart(w.state, "bia_aula", {2});
  TEST_ASSERT_EQUAL(0, counter(w.state, "aula_step"));
  expect_pcs(w.state, false);
}

void test_arrival_and_memory_keep_the_actual_facts_and_standing_pose() {
  engine::GameState state;
  Reader arrival(state, "aula_arrival");
  TEST_ASSERT_TRUE(arrival.said("non dormiva da più di ventiquattr'ore"));
  TEST_ASSERT_EQUAL(0, Reader(state, "aula_arrival").lines.size());
  set(state, "aula_sequence_done");
  Reader memory(state, "aula_desk_3R");
  TEST_ASSERT_TRUE(memory.said("Il nostro primo bacio"));
  TEST_ASSERT_TRUE(memory.said("non era nemmeno la nostra"));
  TEST_ASSERT_TRUE(memory.said("Resti in piedi accanto al banco"));
  TEST_ASSERT_TRUE(memory.said("Tommi nota le cose"));
  TEST_ASSERT_FALSE(memory.said("Ti siedi"));
  TEST_ASSERT_EQUAL(1, flag(state, "memory_aula"));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_published_row_and_corridor_rules_have_one_solution);
  RUN_TEST(test_wrong_pc_resets_lights_but_lit_pc_can_be_read_again);
  RUN_TEST(test_every_unused_wrong_desk_is_rejected_at_every_sequence_step);
  RUN_TEST(test_actual_desk_interactions_unlock_only_at_the_remembered_place);
  RUN_TEST(test_partial_sequence_survives_checkpoint_and_reload);
  RUN_TEST(test_hints_escalate_on_request_or_four_errors_and_can_restart);
  RUN_TEST(test_arrival_and_memory_keep_the_actual_facts_and_standing_pose);
  return UNITY_END();
}
