#include <unity.h>

#include <cstring>
#include <set>
#include <string>

#include "../support/story_harness.h"
#include "game/object_barks.h"

using namespace harness;

namespace {
void set(engine::GameState& state, const char* name) {
  for (std::size_t i = 0; i < gen::story::kFlagCount; ++i) {
    if (std::strcmp(gen::story::kFlagNames[i].name, name) == 0) {
      state.flags[gen::story::kFlagNames[i].id] = true;
      return;
    }
  }
  TEST_FAIL_MESSAGE(name);
}
class Reader : public game::StoryRoom {
 public:
  using StoryRoom::StoryRoom;
  std::string said;
 private:
  void dialogue(const engine::ScriptSpeaker*, const char*, const char* text) override { said += text; said += '\n'; }
};
}
void setUp() { input = engine::Input(); fake::clear_save(); }
void tearDown() {}

void test_every_object_exhausts_its_deck_without_repeats_and_resets_for_replay() {
  for (const auto& group : game::kObjectBarkGroups) {
    TEST_ASSERT_GREATER_THAN(1, group.count);
    TEST_ASSERT_LESS_OR_EQUAL(32, group.count);
    engine::GameState state;
    game::ObjectBarks barks;
    TEST_ASSERT_NULL(barks.choose(group.script, state));
    set(state, group.seen_flag);
    TEST_ASSERT_NULL(barks.choose(group.script, state));
    std::string last;
    for (int round = 0; round < 3; ++round) {
      std::set<std::string> used;
      for (int i = 0; i < group.count; ++i) {
        const char* label = barks.choose(group.script, state);
        TEST_ASSERT_NOT_NULL(label);
        TEST_ASSERT_NOT_EQUAL(last, std::string(label));
        TEST_ASSERT_TRUE(used.emplace(label).second);
        last = label;
      }
      TEST_ASSERT_EQUAL(group.count, used.size());
    }
    engine::GameState fresh;
    TEST_ASSERT_NULL(barks.choose(group.script, fresh));
    set(fresh, group.seen_flag);
    TEST_ASSERT_NULL(barks.choose(group.script, fresh));
  }
}

void test_variants_exist_and_do_not_change_progress_or_rewards() {
  engine::GameState state;
  set(state, "seen_hub_arrival");
  Reader room(scenes, state, synth);
  room.start_in("HUB", "start");
  scenes.start(&room);
  for (int phase = 0; phase < 2; ++phase) {
    if (phase) for (const char* f : {"memory_2", "memory_3", "seen_observer_exit"}) set(state, f);
    for (const auto& group : game::kObjectBarkGroups) {
    std::set<std::string> texts;
    for (int i = 1; i <= group.count; ++i) {
      char label[64];
      std::snprintf(label, sizeof(label), "%s_%d", group.prefix, i);
      const engine::GameState before = state;
      room.said.clear();
      TEST_ASSERT_TRUE_MESSAGE(room.run(label), label);
      TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, nullptr, 0));
      TEST_ASSERT_FALSE(room.said.empty());
      TEST_ASSERT_TRUE(texts.insert(room.said).second);
      TEST_ASSERT_EQUAL_MEMORY(before.flags, state.flags, sizeof(state.flags));
      TEST_ASSERT_EQUAL_MEMORY(before.counters, state.counters, sizeof(state.counters));
    }
    }
  }
}

void test_real_object_dispatch_keeps_two_original_readings_then_varies() {
  engine::GameState state;
  set(state, "seen_hub_arrival");
  Reader room(scenes, state, synth);
  room.start_in("HUB", "start");
  scenes.start(&room);
  room.player().place(144, 110);
  room.player().face(engine::Facing::Up);
  tick(platform::BTN_A); play(room, nullptr, 0);
  const std::string first = room.said;
  room.said.clear();
  tick(platform::BTN_A); play(room, nullptr, 0);
  const std::string second = room.said;
  TEST_ASSERT_TRUE(first != second);
  std::set<std::string> repeats;
  for (int i = 0; i < 4; ++i) {
    room.said.clear();
    tick(platform::BTN_A);
    TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, nullptr, 0));
    TEST_ASSERT_TRUE(repeats.insert(room.said).second);
    TEST_ASSERT_TRUE(room.said != first && room.said != second);
  }
  TEST_ASSERT_EQUAL(4, repeats.size());
  TEST_ASSERT_EQUAL(1, counter(state, "cat_clues"));
}

void test_spellbook_revisit_variants_keep_the_action_menu() {
  engine::GameState state;
  set(state, "seen_library_arrival");
  Reader room(scenes, state, synth);
  TEST_ASSERT_TRUE(room.start_in("LIBRARY", "from_hub"));
  scenes.start(&room);
  room.player().place(292, 240);
  room.player().face(engine::Facing::Left);
  std::set<std::string> variants;
  for (int visit = 0; visit < 6; ++visit) {
    room.said.clear();
    tick(platform::BTN_A);
    for (int t = 0; t < 100 && !room.choice_menu().is_open(); ++t) tick();
    TEST_ASSERT_TRUE(room.choice_menu().is_open());
    if (visit >= 2) TEST_ASSERT_TRUE(variants.insert(room.said).second);
    const int close = 2;
    TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, &close, 1));
  }
  TEST_ASSERT_EQUAL(4, variants.size());
  TEST_ASSERT_EQUAL(1, flag(state, "ex_library_spellbook"));
  TEST_ASSERT_EQUAL(0, flag(state, "memory_1"));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_every_object_exhausts_its_deck_without_repeats_and_resets_for_replay);
  RUN_TEST(test_variants_exist_and_do_not_change_progress_or_rewards);
  RUN_TEST(test_real_object_dispatch_keeps_two_original_readings_then_varies);
  RUN_TEST(test_spellbook_revisit_variants_keep_the_action_menu);
  return UNITY_END();
}
