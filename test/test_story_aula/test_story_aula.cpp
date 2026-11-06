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

void test_distributed_shape_rules_and_dot_order_have_one_physical_route() {
  enum Shape { Triangle, Circle, Diamond, Square };
  int shapes[] = {Triangle, Circle, Diamond, Square};
  const int physical_row[] = {1, 2, 3, 4};
  const char hollow_side[] = {'L', 'L', 'R', 'R'};
  int solutions = 0;
  do {
    const auto circle = std::find(shapes, shapes + 4, Circle) - shapes;
    const auto triangle = std::find(shapes, shapes + 4, Triangle) - shapes;
    if (shapes[3] != Diamond || triangle != circle + 2) continue;
    if (shapes[0] == Square || shapes[3] == Square) continue;
    ++solutions;
    for (int i = 0; i < 4; ++i) {
      const int shape = shapes[i];
      char first[] = {static_cast<char>('0' + physical_row[shape]), hollow_side[shape], '\0'};
      char second[] = {first[0], hollow_side[shape] == 'L' ? 'R' : 'L', '\0'};
      TEST_ASSERT_EQUAL_STRING(kOrder[2 * i], first);
      TEST_ASSERT_EQUAL_STRING(kOrder[2 * i + 1], second);
    }
  } while (std::next_permutation(shapes, shapes + 4));
  TEST_ASSERT_EQUAL(1, solutions);
  engine::GameState state;
  Reader slide(state, "aula_projector");
  TEST_ASSERT_TRUE(slide.said("otto PC contrassegnati, accanto al corridoio centrale"));
  TEST_ASSERT_TRUE(slide.said("Gli altri sono scollegati"));
  TEST_ASSERT_TRUE(slide.said("entrambi i PC contrassegnati prima di cambiare fila"));
  TEST_ASSERT_TRUE(slide.said("Il cerchio precede il triangolo"));
  TEST_ASSERT_TRUE(slide.said("esattamente un'altra coppia"));
  TEST_ASSERT_FALSE(slide.said("rombo"));
  TEST_ASSERT_FALSE(slide.said("quadrato"));
  Reader note(state, "aula_lectern");
  TEST_ASSERT_TRUE(note.said("La coppia col rombo viene dopo tutte le altre"));
  TEST_ASSERT_TRUE(note.said("prima il PC col puntino vuoto, poi quello col puntino pieno"));
  TEST_ASSERT_FALSE(note.said("Inizia dal PC di sinistra"));
  Reader sign(state, "aula_sign");
  TEST_ASSERT_TRUE(sign.said("File numerate dalla cattedra verso l'ingresso"));
  TEST_ASSERT_TRUE(sign.said("Il quadrato non apre e non chiude il percorso"));
}

void test_each_pc_describes_its_visible_shape_and_hollow_or_solid_dot() {
  const char* shape[] = {"triangolo", "triangolo", "cerchio", "cerchio", "rombo", "rombo", "quadrato", "quadrato"};
  const char* dot[] = {"vuoto", "pieno", "vuoto", "pieno", "pieno", "vuoto", "pieno", "vuoto"};
  for (int i = 0; i < 8; ++i) {
    engine::GameState state;
    set(state, "seen_aula_arrival");
    char label[32];
    std::snprintf(label, sizeof(label), "aula_desk_%s", kDesks[i]);
    Reader first(state, label);
    Reader reread(state, label);
    const std::string shape_text = std::string("Sulla cornice del PC: un ") + shape[i];
    const std::string dot_text = std::string("piccolo puntino ") + dot[i];
    TEST_ASSERT_TRUE(first.said(shape_text.c_str()));
    TEST_ASSERT_TRUE(first.said(dot_text.c_str()));
    TEST_ASSERT_TRUE(reread.said(shape_text.c_str()));
    TEST_ASSERT_TRUE(reread.said(dot_text.c_str()));
    TEST_ASSERT_EQUAL(1, counter(state, "aula_step"));
    TEST_ASSERT_EQUAL(0, counter(state, "aula_errors"));
    TEST_ASSERT_EQUAL(0, flag(state, "aula_sequence_done"));
  }
}

void test_wrong_pc_stays_pending_and_lit_pc_rereads_do_not_advance() {
  World w;
  run(w.room, "1R");
  TEST_ASSERT_EQUAL(0, counter(w.state, "aula_errors"));
  TEST_ASSERT_EQUAL(1, counter(w.state, "aula_step"));
  TEST_ASSERT_EQUAL(1, flag(w.state, "aula_pc_1R"));
  TEST_ASSERT_EQUAL(0, flag(w.state, "aula_sequence_done"));
  Reader reread(w.state, "aula_desk_1R");
  TEST_ASSERT_TRUE(reread.said("ATTIVO. Frammento in attesa della verifica."));
  TEST_ASSERT_FALSE(reread.said("FILA"));
  TEST_ASSERT_FALSE(reread.said("PERCORSO INCOERENTE"));
  TEST_ASSERT_EQUAL(1, counter(w.state, "aula_step"));
  TEST_ASSERT_EQUAL(0, counter(w.state, "aula_errors"));
  run(w.room, "2L");
  TEST_ASSERT_EQUAL(2, counter(w.state, "aula_step"));
  TEST_ASSERT_EQUAL(0, counter(w.state, "aula_errors"));
}

void test_every_wrong_prefix_is_rejected_only_after_all_eight_distinct_pcs() {
  for (int step = 0; step < 7; ++step) {
    for (const char* wrong : kDesks) {
      bool already_on = false;
      for (int i = 0; i <= step; ++i) already_on |= std::strcmp(wrong, kOrder[i]) == 0;
      if (already_on) continue;
      engine::GameState state;
      set(state, "seen_aula_arrival");
      std::vector<const char*> route(kOrder, kOrder + step);
      route.push_back(wrong);
      for (const char* desk : kOrder) {
        if (std::find_if(route.begin(), route.end(), [desk](const char* used) {
              return std::strcmp(used, desk) == 0;
            }) == route.end()) route.push_back(desk);
      }
      TEST_ASSERT_EQUAL(8, route.size());
      for (int i = 0; i < 8; ++i) {
        char label[32];
        std::snprintf(label, sizeof(label), "aula_desk_%s", route[i]);
        Reader attempt(state, label);
        TEST_ASSERT_EQUAL(0, flag(state, "aula_sequence_done"));
        TEST_ASSERT_EQUAL(0, flag(state, "memory_aula"));
        if (i < 7) {
          TEST_ASSERT_EQUAL(i + 1, counter(state, "aula_step"));
          TEST_ASSERT_EQUAL(0, counter(state, "aula_errors"));
          TEST_ASSERT_FALSE(attempt.said("PERCORSO INCOERENTE"));
          TEST_ASSERT_FALSE(attempt.said("IL POSTO È"));
          TEST_ASSERT_FALSE(attempt.said("\""));
        } else {
          TEST_ASSERT_TRUE(attempt.said("PERCORSO INCOERENTE"));
          TEST_ASSERT_EQUAL(1, counter(state, "aula_errors"));
          TEST_ASSERT_EQUAL(0, counter(state, "aula_step"));
          TEST_ASSERT_EQUAL(0, flag(state, "aula_bad_order"));
          expect_pcs(state, false);
        }
      }
      for (const char* desk : kOrder) {
        char label[32];
        std::snprintf(label, sizeof(label), "aula_desk_%s", desk);
        Reader retry(state, label);
      }
      TEST_ASSERT_EQUAL(1, flag(state, "aula_sequence_done"));
      TEST_ASSERT_EQUAL(0, flag(state, "memory_aula"));
    }
  }
}

void test_correct_prefix_also_hides_fragments_and_rereads_do_not_advance() {
  engine::GameState state;
  set(state, "seen_aula_arrival");
  for (int i = 0; i < 7; ++i) {
    char label[32];
    std::snprintf(label, sizeof(label), "aula_desk_%s", kOrder[i]);
    Reader first(state, label);
    Reader reread(state, label);
    TEST_ASSERT_TRUE(first.said("ATTIVO. Frammento in attesa della verifica."));
    TEST_ASSERT_EQUAL(first.lines.size(), reread.lines.size());
    TEST_ASSERT_EQUAL_STRING(first.lines.back().c_str(), reread.lines.back().c_str());
    TEST_ASSERT_FALSE(first.said("\""));
    TEST_ASSERT_EQUAL(i + 1, counter(state, "aula_step"));
    TEST_ASSERT_EQUAL(0, counter(state, "aula_errors"));
  }
  Reader last(state, "aula_desk_3L");
  TEST_ASSERT_TRUE(last.said("IL POSTO È IN PENULTIMA FILA A DESTRA"));
  Reader fragment(state, "aula_desk_1L");
  TEST_ASSERT_TRUE(fragment.said("PENULTIMA"));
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

void test_incorrect_partial_sequence_survives_checkpoint_and_reload() {
  World w;
  const char* route[] = {"2R", "2L", "4R", "4L", "1L", "1R", "3R", "3L"};
  for (int i = 0; i < 4; ++i) run(w.room, route[i]);
  engine::GameState restored;
  engine::SavePoint where;
  TEST_ASSERT_TRUE(engine::load_game(restored, where));
  TEST_ASSERT_EQUAL(4, counter(restored, "aula_step"));
  TEST_ASSERT_EQUAL(0, counter(restored, "aula_errors"));
  TEST_ASSERT_EQUAL(1, flag(restored, "aula_bad_order"));
  game::StoryRoom resumed(scenes, restored, w.audio);
  TEST_ASSERT_TRUE(resumed.start_in(where.room, where.spawn));
  scenes.start(&resumed);
  for (int i = 4; i < 8; ++i) run(resumed, route[i]);
  TEST_ASSERT_EQUAL(0, flag(restored, "aula_sequence_done"));
  TEST_ASSERT_EQUAL(0, flag(restored, "memory_aula"));
  TEST_ASSERT_EQUAL(0, flag(restored, "aula_bad_order"));
  TEST_ASSERT_EQUAL(0, counter(restored, "aula_step"));
  TEST_ASSERT_EQUAL(1, counter(restored, "aula_errors"));
  expect_pcs(restored, false);
}

void test_hints_escalate_without_spelling_the_route_and_restart_clears_pending_order() {
  World w;
  Reader first(w.state, "bia_aula", {0});
  TEST_ASSERT_TRUE(first.said("Prima le forme sulle cornici"));
  Reader second(w.state, "bia_aula", {0});
  TEST_ASSERT_TRUE(second.said("Tieni da parte la coppia che deve chiudere"));
  TEST_ASSERT_FALSE(second.said("2, 4, 1, 3"));
  TEST_ASSERT_FALSE(second.said("2L, 2R"));
  engine::GameState stuck;
  set(stuck, "aula_errors", 4);
  Reader direct(stuck, "bia_aula", {0});
  TEST_ASSERT_TRUE(direct.said("guarda il puntino. Non il lato"));
  TEST_ASSERT_FALSE(direct.said("2L, 2R"));
  run(w.room, "1L");
  TEST_ASSERT_EQUAL(1, flag(w.state, "aula_bad_order"));
  Reader restart(w.state, "bia_aula", {2});
  TEST_ASSERT_EQUAL(0, counter(w.state, "aula_step"));
  TEST_ASSERT_EQUAL(0, flag(w.state, "aula_bad_order"));
  expect_pcs(w.state, false);
}

void test_arrival_and_memory_keep_the_actual_facts_and_standing_pose() {
  engine::GameState state;
  set(state, "bia_following");
  Reader arrival(state, "aula_arrival");
  TEST_ASSERT_TRUE(arrival.said("non dormiva da più di ventiquattr'ore"));
  TEST_ASSERT_TRUE(arrival.said("Ti aspetto in fondo."));
  TEST_ASSERT_FALSE(arrival.said("Come quel giorno"));
  TEST_ASSERT_EQUAL(0, Reader(state, "aula_arrival").lines.size());
  set(state, "aula_sequence_done");
  Reader memory(state, "aula_desk_3R");
  TEST_ASSERT_TRUE(memory.said("Bia ti prende la mano"));
  TEST_ASSERT_TRUE(memory.said("non era nemmeno la nostra"));
  TEST_ASSERT_TRUE(memory.said("Restate in piedi accanto al banco"));
  TEST_ASSERT_TRUE(memory.said("Mwah."));
  TEST_ASSERT_TRUE(memory.said("Non ho visto niente."));
  TEST_ASSERT_FALSE(memory.said("Ti siedi"));
  TEST_ASSERT_EQUAL(1, flag(state, "memory_aula"));
  Reader again(state, "aula_desk_3R");
  TEST_ASSERT_TRUE(again.said("Non serve rifare il percorso"));
}

// Il ricordo resta sottinteso: Bia non lo chiama mai per nome.
void test_bia_never_names_the_kiss() {
  const char* labels[] = {"aula_arrival", "aula_desk_3R", "bia_aula"};
  engine::GameState state;
  set(state, "bia_following");
  set(state, "aula_sequence_done");
  for (const char* label : labels) {
    Reader reader(state, label, std::strcmp(label, "bia_aula") == 0 ? std::vector<int>{1} : std::vector<int>{});
    for (const auto& line : reader.lines) {
      for (const char* word : {"bacio", "ricordo", "primo bacio"}) {
        TEST_ASSERT_TRUE_MESSAGE(line.find(word) == std::string::npos, line.c_str());
      }
    }
  }
  Reader again(state, "aula_desk_3R");
  for (const auto& line : again.lines) TEST_ASSERT_TRUE_MESSAGE(line.find("bacio") == std::string::npos, line.c_str());
}

uint32_t render_hash(engine::Scene& scene, int x, int y, int width, int height) {
  LGFX_Sprite band;
  band.setColorDepth(16);
  band.createSprite(engine::Canvas::kWidth, 32);
  uint32_t hash = 2166136261u;
  for (int top = 0; top < 320; top += 32) {
    engine::Canvas canvas(band, top);
    scene.draw(canvas);
    for (int py = std::max(top, y); py < std::min(top + 32, y + height); ++py) {
      for (int px = x; px < x + width; ++px) hash = (hash ^ canvas.row(py)[px]) * 16777619u;
    }
  }
  return hash;
}

void test_memory_scene_shows_the_heart_above_bia_and_saves() {
  World w;
  for (const char* desk : kOrder) run(w.room, desk);
  // Tommi legge il monitor dal corridoio, come nel gioco: Bia lo raggiunge lì.
  w.room.player().place(266, 214);
  w.room.player().face(engine::Facing::Right);
  const engine::Actor* bia = w.room.find_actor("bia");
  TEST_ASSERT_TRUE(w.room.run("aula_desk_3R"));
  std::vector<std::pair<int, uint32_t>> pages;
  for (int t = 0; t < 3000 && w.room.script_running(); ++t) {
    const bool ready = w.room.dialog().is_open() && w.room.dialog().page_complete();
    if (ready && !w.room.walking()) {
      const int top = bia->y() - bia->sheet()->anchor_y;
      pages.emplace_back(bia->x() * 1000 + bia->y(), render_hash(w.room, bia->x() - 6, top - 16, 12, 16));
      if (pages.size() > 1 && pages.back().second != pages[pages.size() - 2].second) {
        snapshot(w.room, "aula_memory_heart");
      }
    }
    tick(ready ? platform::BTN_A : platform::BTN_B);
  }
  TEST_ASSERT_FALSE(w.room.script_running());
  TEST_ASSERT_EQUAL(1, flag(w.state, "memory_aula"));
  for (int t = 0; t < 120; ++t) tick();
  // Senza bia_met resta dov'è: il cuore se n'è andato e lo spazio sopra di lei torna vuoto.
  const int top = bia->y() - bia->sheet()->anchor_y;
  const uint32_t empty = render_hash(w.room, bia->x() - 6, top - 16, 12, 16);
  const int where = bia->x() * 1000 + bia->y();
  int with_heart = 0;
  int without = 0;
  for (const auto& [at, hash] : pages) {
    if (at != where) continue;
    (hash == empty ? without : with_heart) += 1;
  }
  TEST_ASSERT_GREATER_THAN(0, without);
  TEST_ASSERT_GREATER_THAN(0, with_heart);
  snapshot(w.room, "aula_memory_after");
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_distributed_shape_rules_and_dot_order_have_one_physical_route);
  RUN_TEST(test_each_pc_describes_its_visible_shape_and_hollow_or_solid_dot);
  RUN_TEST(test_wrong_pc_stays_pending_and_lit_pc_rereads_do_not_advance);
  RUN_TEST(test_every_wrong_prefix_is_rejected_only_after_all_eight_distinct_pcs);
  RUN_TEST(test_correct_prefix_also_hides_fragments_and_rereads_do_not_advance);
  RUN_TEST(test_actual_desk_interactions_unlock_only_at_the_remembered_place);
  RUN_TEST(test_partial_sequence_survives_checkpoint_and_reload);
  RUN_TEST(test_incorrect_partial_sequence_survives_checkpoint_and_reload);
  RUN_TEST(test_hints_escalate_without_spelling_the_route_and_restart_clears_pending_order);
  RUN_TEST(test_arrival_and_memory_keep_the_actual_facts_and_standing_pose);
  RUN_TEST(test_bia_never_names_the_kiss);
  RUN_TEST(test_memory_scene_shows_the_heart_above_bia_and_saves);
  return UNITY_END();
}
