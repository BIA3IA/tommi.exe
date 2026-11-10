#include <unity.h>

#include "../support/story_harness.h"

using namespace harness;

namespace {

uint32_t above_cat(game::StoryRoom& room) {
  const engine::Actor* cat = room.find_actor("cat");
  return render_hash(room, cat->x() - 6, cat->y() - 56, 12, 16);
}

uint32_t cat_eyes(game::StoryRoom& room) {
  const engine::Actor* cat = room.find_actor("cat");
  return render_hash(room, cat->x() - 8, cat->y() - 24, 16, 3);
}

// Avvia ACCAREZZA e si ferma sulla battuta del gatto, con il dialogo ancora aperto.
void start_pet(game::StoryRoom& room) {
  TEST_ASSERT_TRUE(room.run("cat_interact"));
  for (int t = 0; t < 300 && !room.choice_menu().is_open(); ++t) {
    tick(room.dialog().is_open() ? platform::BTN_A : 0);
  }
  TEST_ASSERT_TRUE(room.choice_menu().is_open());
  tick(platform::BTN_RIGHT | platform::BTN_DOWN);
  tick(platform::BTN_A);
  for (int t = 0; t < 30 && !room.dialog().is_open(); ++t) tick();
  TEST_ASSERT_TRUE(room.dialog().is_open());
}

void finish(game::StoryRoom& room) {
  for (int t = 0; t < 600 && room.script_running(); ++t) {
    tick(room.dialog().is_open() && room.dialog().page_complete() ? platform::BTN_A : platform::BTN_B);
  }
  TEST_ASSERT_FALSE(room.script_running());
}

int pets(const engine::GameState& state) { return counter(state, "cat_pets"); }

}  // namespace

void setUp() { input = engine::Input(); fake::clear_save(); }
void tearDown() {}

void test_petting_shows_a_heart_that_floats_away() {
  engine::GameState state;
  set(state, "seen_hub_arrival");
  game::StoryRoom room(scenes, state, synth);
  TEST_ASSERT_TRUE(room.start_in("HUB", "start"));
  scenes.start(&room);
  const uint32_t empty = above_cat(room);

  start_pet(room);
  TEST_ASSERT_EQUAL(1, pets(state));
  TEST_ASSERT_NOT_EQUAL(empty, above_cat(room));
  snapshot(room, "cat_heart");

  finish(room);
  for (int t = 0; t < 60; ++t) tick();
  TEST_ASSERT_EQUAL_HEX32(empty, above_cat(room));
}

void test_tenth_pet_closes_the_eyes_until_after_the_line() {
  engine::GameState state;
  set(state, "seen_hub_arrival");
  game::StoryRoom room(scenes, state, synth);
  TEST_ASSERT_TRUE(room.start_in("HUB", "start"));
  scenes.start(&room);
  room.find_actor("cat")->face(engine::Facing::Right);

  for (int i = 0; i < 9; ++i) {
    start_pet(room);
    finish(room);
  }
  TEST_ASSERT_EQUAL(9, pets(state));
  engine::Actor* cat = room.find_actor("cat");
  // Riferimento: lo stesso fotogramma fermo frontale, ma senza palpebre.
  cat->face(engine::Facing::Down);
  cat->still = true;
  const uint32_t open = cat_eyes(room);
  cat->still = false;
  cat->face(engine::Facing::Right);

  start_pet(room);
  TEST_ASSERT_EQUAL(10, pets(state));
  TEST_ASSERT_EQUAL(static_cast<int>(engine::Facing::Down), static_cast<int>(cat->facing()));
  for (int t = 0; t < 60; ++t) tick();
  TEST_ASSERT_TRUE(room.dialog().is_open());
  TEST_ASSERT_TRUE(cat->still);
  const uint32_t closed = cat_eyes(room);
  TEST_ASSERT_NOT_EQUAL(open, closed);
  snapshot(room, "cat_purr");

  finish(room);
  for (int t = 0; t < 25; ++t) tick();
  TEST_ASSERT_EQUAL_HEX32(closed, cat_eyes(room));
  for (int t = 0; t < 10; ++t) tick();
  TEST_ASSERT_FALSE(cat->still);
  TEST_ASSERT_NOT_EQUAL(closed, cat_eyes(room));
}

void test_reactions_freeze_in_pause_and_reset_on_room_change() {
  engine::GameState state;
  set(state, "seen_hub_arrival");
  set(state, "seen_library_arrival");
  game::StoryRoom room(scenes, state, synth);
  TEST_ASSERT_TRUE(room.start_in("HUB", "start"));
  scenes.start(&room);
  const uint32_t empty = above_cat(room);

  start_pet(room);
  const uint32_t heart = above_cat(room);
  tick(platform::BTN_MENU);
  TEST_ASSERT_TRUE(room.paused());
  for (int t = 0; t < 90; ++t) tick();
  tick(platform::BTN_MENU);
  TEST_ASSERT_FALSE(room.paused());
  TEST_ASSERT_EQUAL_HEX32(heart, above_cat(room));

  finish(room);
  TEST_ASSERT_TRUE(room.start_in("LIBRARY", "from_hub"));
  TEST_ASSERT_TRUE(room.start_in("HUB", "start"));
  TEST_ASSERT_EQUAL_HEX32(empty, above_cat(room));
}

void test_accepted_kiss_shows_a_heart_above_bia() {
  engine::GameState state;
  set(state, "seen_hub_arrival");
  game::StoryRoom room(scenes, state, synth);
  TEST_ASSERT_TRUE(room.start_in("HUB", "start"));
  scenes.start(&room);
  const engine::Actor* bia = room.find_actor("bia");
  // Tommi accanto alla panchina, come quando le parla: il dialogo va in basso e non copre Bia.
  room.find_actor("tommi")->place(bia->x() + 64, bia->y() + 32);

  TEST_ASSERT_TRUE(room.run("bia_hub"));
  for (int t = 0; t < 600 && !room.choice_menu().is_open(); ++t) {
    tick(room.dialog().is_open() && room.dialog().page_complete() ? platform::BTN_A : platform::BTN_B);
  }
  TEST_ASSERT_TRUE(room.choice_menu().is_open());
  // Prima della domanda è già scesa dalla panchina: il cuore va sopra di lei, dov'è adesso.
  TEST_ASSERT_FALSE(room.walking());
  const int x = bia->x(), top = bia->y() - bia->sheet()->anchor_y;
  const uint32_t empty = render_hash(room, x - 6, top - 16, 12, 16);
  tick(platform::BTN_A);  // SÌ
  for (int t = 0; t < 30 && !room.dialog().is_open(); ++t) tick();
  TEST_ASSERT_EQUAL(1, flag(state, "kiss_1"));
  TEST_ASSERT_NOT_EQUAL(empty, render_hash(room, x - 6, top - 16, 12, 16));
  snapshot(room, "bia_heart");

  for (int t = 0; t < 60; ++t) tick();
  TEST_ASSERT_EQUAL(x, bia->x());
  TEST_ASSERT_EQUAL_HEX32(empty, render_hash(room, x - 6, top - 16, 12, 16));
}

void test_final_hub_petting_uses_the_cat_by_the_door() {
  engine::GameState state;
  for (const char* flag : {"seen_hub_arrival", "seen_hub_return_1", "seen_hub_return_2", "seen_hub_apparition",
                           "memory_1", "memory_2", "memory_aula", "memory_3"}) set(state, flag);
  game::StoryRoom room(scenes, state, synth);
  TEST_ASSERT_TRUE(room.start_in("HUB", "start"));
  scenes.start(&room);
  room.player().place(280, 120);
  room.player().face(engine::Facing::Up);
  tick(platform::BTN_A);
  TEST_ASSERT_TRUE(room.choice_menu().is_open());
  tick(platform::BTN_RIGHT);
  tick(platform::BTN_A);
  for (int t = 0; t < 30 && !room.dialog().is_open(); ++t) tick();
  TEST_ASSERT_TRUE(room.dialog().is_open());
  TEST_ASSERT_EQUAL(1, pets(state));
  const Frame frame = capture(room);
  const auto heart_pixels = [&frame](int x, int y) {
    int count = 0;
    for (int py = y - 60; py < y - 30; ++py) {
      for (int px = x - 10; px < x + 10; ++px) count += frame[py * 480 + px] == 0xB4F2;
    }
    return count;
  };
  TEST_ASSERT_GREATER_THAN(0, heart_pixels(280, 92));
  TEST_ASSERT_EQUAL(0, heart_pixels(300, 250));
  TEST_ASSERT_EQUAL(280, room.find_actor("cat")->x());
  TEST_ASSERT_EQUAL(92, room.find_actor("cat")->y());
}

void test_scripted_walk_uses_the_visible_cat_when_the_map_has_two_instances() {
  engine::GameState state;
  set(state, "memory_3");
  set(state, "seen_hub_arrival");
  set(state, "seen_hub_apparition");
  game::StoryRoom room(scenes, state, synth);
  TEST_ASSERT_TRUE(room.start_in("HUB", "start"));
  scenes.start(&room);
  TEST_ASSERT_TRUE(room.walk("cat", 288, 100));
  for (int t = 0; t < 100 && room.walking(); ++t) tick();
  TEST_ASSERT_FALSE(room.walking());
  TEST_ASSERT_EQUAL(288, room.find_actor("cat")->x());
  TEST_ASSERT_EQUAL(100, room.find_actor("cat")->y());
  set(state, "memory_3", 0);
  TEST_ASSERT_EQUAL(300, room.find_actor("cat")->x());
  TEST_ASSERT_EQUAL(250, room.find_actor("cat")->y());
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_petting_shows_a_heart_that_floats_away);
  RUN_TEST(test_tenth_pet_closes_the_eyes_until_after_the_line);
  RUN_TEST(test_reactions_freeze_in_pause_and_reset_on_room_change);
  RUN_TEST(test_accepted_kiss_shows_a_heart_above_bia);
  RUN_TEST(test_final_hub_petting_uses_the_cat_by_the_door);
  RUN_TEST(test_scripted_walk_uses_the_visible_cat_when_the_map_has_two_instances);
  return UNITY_END();
}
