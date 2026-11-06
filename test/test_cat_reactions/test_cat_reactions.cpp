#include <unity.h>

#include <cstring>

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

uint32_t render_hash(engine::Scene& scene, int x, int y, int width, int height) {
  LGFX_Sprite band;
  band.setColorDepth(16);
  band.createSprite(engine::Canvas::kWidth, 32);
  uint32_t hash = 2166136261u;
  for (int top = 0; top < 320; top += 32) {
    engine::Canvas canvas(band, top);
    scene.draw(canvas);
    for (int py = top; py < top + 32; ++py) {
      if (py < y || py >= y + height) continue;
      for (int px = x; px < x + width; ++px) hash = (hash ^ canvas.row(py)[px]) * 16777619u;
    }
  }
  return hash;
}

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

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_petting_shows_a_heart_that_floats_away);
  RUN_TEST(test_tenth_pet_closes_the_eyes_until_after_the_line);
  RUN_TEST(test_reactions_freeze_in_pause_and_reset_on_room_change);
  RUN_TEST(test_accepted_kiss_shows_a_heart_above_bia);
  return UNITY_END();
}
