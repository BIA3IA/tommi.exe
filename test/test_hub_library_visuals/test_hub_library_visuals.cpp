#include <unity.h>

#include <cstring>

#include "engine/save.h"
#include "../support/story_harness.h"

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

uint32_t render_hash(engine::Scene& scene, int x = 0, int y = 0, int width = 480, int height = 320) {
  LGFX_Sprite band;
  band.setColorDepth(16);
  band.createSprite(engine::Canvas::kWidth, 32);
  uint32_t hash = 2166136261u;
  for (int top = 0; top < 320; top += 32) {
    engine::Canvas canvas(band, top);
    scene.draw(canvas);
    for (int py = top; py < top + 32; ++py) {
      if (py < y || py >= y + height) continue;
      for (int px = x; px < x + width; ++px) {
        hash = (hash ^ canvas.row(py)[px]) * 16777619u;
      }
    }
  }
  return hash;
}

}  // namespace

void setUp() { input = engine::Input(); fake::clear_save(); }
void tearDown() {}

void test_hub_seals_update_live_and_scenery_survives_pause_and_room_switches() {
  engine::GameState state;
  set(state, "seen_hub_arrival");
  game::StoryRoom room(scenes, state, synth);
  TEST_ASSERT_TRUE(room.start_in("HUB", "start"));
  scenes.start(&room);
  const uint32_t initial = render_hash(room);
  snapshot(room, "hub_new_initial");
  set(state, "memory_1");
  const uint32_t first = render_hash(room);
  TEST_ASSERT_NOT_EQUAL(initial, first);
  tick(platform::BTN_MENU);
  TEST_ASSERT_TRUE(room.paused());
  tick(platform::BTN_MENU);
  TEST_ASSERT_FALSE(room.paused());
  TEST_ASSERT_EQUAL_HEX32(first, render_hash(room));

  TEST_ASSERT_TRUE(room.start_in("LIBRARY", "from_hub"));
  TEST_ASSERT_TRUE(room.start_in("HUB", "start"));
  TEST_ASSERT_EQUAL_HEX32(first, render_hash(room));
  set(state, "memory_2");
  const uint32_t second = render_hash(room);
  TEST_ASSERT_NOT_EQUAL(first, second);
  set(state, "memory_3");
  TEST_ASSERT_NOT_EQUAL(second, render_hash(room));
  snapshot(room, "hub_new_three_memories");
}

void test_library_ledger_opens_after_solving_and_restores_from_the_checkpoint() {
  engine::GameState state;
  set(state, "seen_library_arrival");
  game::StoryRoom room(scenes, state, synth);
  TEST_ASSERT_TRUE(room.start_in("LIBRARY", "from_hub"));
  scenes.start(&room);
  const uint32_t closed = render_hash(room, 224, 64, 32, 32);
  snapshot(room, "library_new_before");
  TEST_ASSERT_TRUE(room.run("library_accuse"));
  const int correct = 1;
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, &correct, 1));
  TEST_ASSERT_EQUAL(1, flag(state, "memory_1"));
  const uint32_t opened = render_hash(room, 224, 64, 32, 32);
  TEST_ASSERT_NOT_EQUAL(closed, opened);
  snapshot(room, "library_new_solved");

  engine::GameState loaded;
  engine::SavePoint where;
  TEST_ASSERT_TRUE(engine::load_game(loaded, where));
  game::StoryRoom restarted(scenes, loaded, synth);
  TEST_ASSERT_TRUE(restarted.start_in(where.room, where.spawn));
  scenes.start(&restarted);
  TEST_ASSERT_EQUAL_HEX32(opened, render_hash(restarted, 224, 64, 32, 32));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_hub_seals_update_live_and_scenery_survives_pause_and_room_switches);
  RUN_TEST(test_library_ledger_opens_after_solving_and_restores_from_the_checkpoint);
  return UNITY_END();
}
