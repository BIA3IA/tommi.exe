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

void walk(uint8_t buttons) {
  fake::set_buttons(buttons);
  for (int ms = 0; ms < 33; ++ms) input.poll(++now);
  input.update();
  scenes.update(input);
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
  set(state, "memory_aula");
  const uint32_t third = render_hash(room);
  TEST_ASSERT_NOT_EQUAL(second, third);
  set(state, "memory_3");
  TEST_ASSERT_NOT_EQUAL(third, render_hash(room));
  snapshot(room, "hub_new_four_memories");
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
  const int correct[] = {1, 1};
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, correct, 2));
  TEST_ASSERT_EQUAL(0, flag(state, "memory_1"));
  TEST_ASSERT_EQUAL_HEX32(closed, render_hash(room, 224, 64, 32, 32));
  // Il registro si apre solo con lo scaffale dei nomi in ordine: scambi 1-2, 3-5 e 4-5.
  TEST_ASSERT_TRUE(room.run("library_name_shelf"));
  const int shelf[] = {0, 0, 1, 0, 2, 3, 1, 0, 3, 0, 3, 1};
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, shelf, 12));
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
  tick(platform::BTN_MENU);
  TEST_ASSERT_TRUE(restarted.paused());
  tick(platform::BTN_MENU);
  TEST_ASSERT_FALSE(restarted.paused());
  TEST_ASSERT_EQUAL_HEX32(opened, render_hash(restarted, 224, 64, 32, 32));
}

void test_library_dialogue_preserves_the_shelves_and_both_ledger_states() {
  for (int complete = 0; complete < 2; ++complete) {
    engine::GameState state;
    set(state, "seen_library_arrival");
    if (complete) set(state, "memory_1");
    game::StoryRoom room(scenes, state, synth);
    TEST_ASSERT_TRUE(room.start_in("LIBRARY", "from_hub"));
    scenes.start(&room);
    const uint32_t ledger = render_hash(room, 224, 64, 32, 32);
    const uint32_t shelf = render_hash(room, 32, 0, 160, 64);
    TEST_ASSERT_TRUE(room.run("library_black_ledger"));
    for (int t = 0; t < 60 && !room.dialog().is_open(); ++t) tick();
    TEST_ASSERT_TRUE(room.dialog().is_open());
    tick(platform::BTN_B);
    TEST_ASSERT_EQUAL_HEX32(ledger, render_hash(room, 224, 64, 32, 32));
    TEST_ASSERT_EQUAL_HEX32(shelf, render_hash(room, 32, 0, 160, 64));
    snapshot(room, complete ? "library_dialogue_open" : "library_dialogue_locked");
    TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, nullptr, 0));
  }
}

void test_hub_dialogue_keeps_the_room_visible_at_zero_and_four_memories() {
  for (int complete = 0; complete < 2; ++complete) {
    engine::GameState state;
    set(state, "seen_hub_arrival");
    if (complete) {
      set(state, "memory_1");
      set(state, "memory_2");
      set(state, "memory_aula");
      set(state, "memory_3");
    }
    game::StoryRoom room(scenes, state, synth);
    TEST_ASSERT_TRUE(room.start_in("HUB", "start"));
    scenes.start(&room);
    room.player().place(112, 184);
    const uint32_t bench = render_hash(room, 32, 64, 64, 32);
    TEST_ASSERT_TRUE(room.run("bia_hub"));
    for (int t = 0; t < 60 && !room.dialog().is_open(); ++t) tick();
    TEST_ASSERT_TRUE(room.dialog().is_open());
    tick(platform::BTN_B);
    TEST_ASSERT_EQUAL_HEX32(bench, render_hash(room, 32, 64, 64, 32));
    snapshot(room, complete ? "hub_dialogue_four_memories" : "hub_dialogue_initial");
  }
}

void test_bia_stands_off_the_bench_and_can_be_reached_without_blocking_the_library() {
  engine::GameState state;
  set(state, "seen_hub_arrival");
  game::StoryRoom room(scenes, state, synth);
  TEST_ASSERT_TRUE(room.start_in("HUB", "start"));
  scenes.start(&room);
  const auto* bia = room.find_actor("bia");
  TEST_ASSERT_NOT_NULL(bia);
  TEST_ASSERT_GREATER_OR_EQUAL(96, bia->y() - bia->sheet()->anchor_y);
  TEST_ASSERT_FALSE(room.room()->solid[(bia->y() - 1) / 32 * 15 + bia->x() / 32]);
  // L'alberello occupa la strada diretta a ovest: si passa prima sopra, poi verso la panca.
  for (int t = 0; t < 40 && room.player().y() > bia->y() + 24; ++t) walk(platform::BTN_UP);
  for (int t = 0; t < 80 && room.player().x() > bia->x(); ++t) walk(platform::BTN_LEFT);
  TEST_ASSERT_INT_WITHIN(3, bia->x(), room.player().x());
  TEST_ASSERT_INT_WITHIN(3, bia->y() + 24, room.player().y());
  room.player().face(engine::Facing::Up);
  tick(platform::BTN_A);
  for (int t = 0; t < 60 && !room.dialog().is_open(); ++t) tick();
  TEST_ASSERT_TRUE(room.dialog().is_open());
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, nullptr, 0));
  TEST_ASSERT_EQUAL(1, flag(state, "bia_met"));

  TEST_ASSERT_TRUE(room.start_in("HUB", "from_library"));
  for (int t = 0; t < 20 && !scenes.transitioning(); ++t) walk(platform::BTN_LEFT);
  TEST_ASSERT_TRUE(scenes.transitioning());
  for (int t = 0; t < 90 && scenes.transitioning(); ++t) tick();
  TEST_ASSERT_EQUAL_STRING("LIBRARY", room.room()->name);
}

void test_aula_monitor_lights_after_the_actual_first_pc_and_after_reload() {
  engine::GameState state;
  set(state, "seen_aula_arrival");
  game::StoryRoom room(scenes, state, synth);
  TEST_ASSERT_TRUE(room.start_in("AULA", "from_hub"));
  scenes.start(&room);
  const uint32_t off = render_hash(room, 158, 146, 28, 5);
  TEST_ASSERT_TRUE(room.run("aula_desk_2L"));
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, nullptr, 0));
  TEST_ASSERT_EQUAL(1, flag(state, "aula_pc_2L"));
  const uint32_t on = render_hash(room, 158, 146, 28, 5);
  TEST_ASSERT_NOT_EQUAL(off, on);
  engine::GameState loaded;
  engine::SavePoint where;
  TEST_ASSERT_TRUE(engine::load_game(loaded, where));
  game::StoryRoom restarted(scenes, loaded, synth);
  TEST_ASSERT_TRUE(restarted.start_in(where.room, where.spawn));
  scenes.start(&restarted);
  TEST_ASSERT_EQUAL_HEX32(on, render_hash(restarted, 158, 146, 28, 5));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_hub_seals_update_live_and_scenery_survives_pause_and_room_switches);
  RUN_TEST(test_library_ledger_opens_after_solving_and_restores_from_the_checkpoint);
  RUN_TEST(test_library_dialogue_preserves_the_shelves_and_both_ledger_states);
  RUN_TEST(test_hub_dialogue_keeps_the_room_visible_at_zero_and_four_memories);
  RUN_TEST(test_bia_stands_off_the_bench_and_can_be_reached_without_blocking_the_library);
  RUN_TEST(test_aula_monitor_lights_after_the_actual_first_pc_and_after_reload);
  return UNITY_END();
}
