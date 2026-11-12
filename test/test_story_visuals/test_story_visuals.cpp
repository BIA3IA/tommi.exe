#include <unity.h>

#include <vector>

#include "../support/story_harness.h"
#include "engine/image.h"

using namespace harness;

namespace {

void image_visible(game::StoryRoom& room, const gen::img::Image& image, int x, int y, engine::ImageRect source = {}) {
  const int width = source.w < 0 ? image.width : source.w;
  const int height = source.h < 0 ? image.height : source.h;
  LGFX_Sprite band;
  band.setColorDepth(16);
  band.createSprite(engine::Canvas::kWidth, 32);
  for (int top = 0; top < engine::Canvas::kHeight; top += 32) {
    engine::Canvas canvas(band, top);
    room.draw(canvas);
    for (int py = top; py < top + 32; ++py) {
      if (py < y || py >= y + height) continue;
      for (int px = 0; px < width; ++px) {
        const uint8_t index = image.pixels[(source.y + py - y) * image.width + source.x + px];
        if (index) TEST_ASSERT_EQUAL_HEX16(image.palette[index], canvas.row(py)[x + px]);
      }
    }
  }
}

void assert_observer_eye_open(game::StoryRoom& room) {
  const Frame pixels = capture([&](engine::Canvas& canvas) { room.draw(canvas); });
  int lit = 0;
  for (int y = 26; y < 74; ++y) {
    for (int x = 164; x < 316; ++x) {
      const uint16_t pixel = pixels[y * engine::Canvas::kWidth + x];
      const uint16_t color = static_cast<uint16_t>((pixel >> 8) | (pixel << 8));
      if (((color >> 11) & 31) * 8 + ((color >> 5) & 63) * 4 + (color & 31) * 8 > 200) ++lit;
    }
  }
  TEST_ASSERT_GREATER_THAN(1000, lit);
}

std::vector<uint16_t> g5_area(game::StoryRoom& room) {
  std::vector<uint16_t> pixels;
  LGFX_Sprite band;
  band.setColorDepth(16);
  band.createSprite(engine::Canvas::kWidth, 32);
  for (int top = 0; top < 200; top += 32) {
    engine::Canvas canvas(band, top);
    room.draw(canvas);
    for (int y = top; y < top + 32 && y < 200; ++y) {
      if (y < 16 || y >= 160) continue;
      for (int x = 304; x < 448; ++x) pixels.push_back(canvas.row(y)[x]);
    }
  }
  return pixels;
}

}  // namespace

void setUp() { input = engine::Input(); fake::clear_save(); }
void tearDown() {}

void test_kuromi_stays_visible_above_dialogues_and_choices_at_the_table() {
  engine::GameState state;
  set(state, "seen_station_arrival");
  game::StoryRoom room(scenes, state, synth);
  room.start_in("STATION", "from_hub");
  scenes.start(&room);
  room.player().place(240, 222);
  TEST_ASSERT_TRUE(room.run("station_kuromi"));
  tick();
  TEST_ASSERT_TRUE(room.dialog().is_open());
  image_visible(room, gen::img::images_pink_kuromi_note, 176, 32);
  snapshot(room, "kuromi_dialogue");
  for (int i = 0; i < 600 && !room.choice_menu().is_open(); ++i) {
    tick(room.dialog().is_open() ? (room.dialog().page_complete() ? platform::BTN_A : platform::BTN_B) : 0);
  }
  TEST_ASSERT_TRUE(room.choice_menu().is_open());
  image_visible(room, gen::img::images_pink_kuromi_note, 176, 32);
  snapshot(room, "kuromi_pickup");
}

void test_station_train_blocks_the_exit_and_freezes_during_pause() {
  engine::GameState state;
  set(state, "seen_station_arrival");
  set(state, "memory_2");
  game::StoryRoom room(scenes, state, synth);
  room.start_in("STATION", "from_hub");
  scenes.start(&room);
  TEST_ASSERT_TRUE(room.run("station_exit"));
  tick();
  TEST_ASSERT_TRUE(room.script_running());
  TEST_ASSERT_FALSE(room.dialog().is_open());
  tick(platform::BTN_MENU);
  for (int i = 0; i < 600; ++i) tick();
  TEST_ASSERT_TRUE(room.paused());
  TEST_ASSERT_EQUAL_STRING("STATION", room.room()->name);
  TEST_ASSERT_FALSE(room.dialog().is_open());
  tick(platform::BTN_MENU);
  TEST_ASSERT_FALSE(room.paused());
  TEST_ASSERT_FALSE(room.dialog().is_open());
  for (int i = 0; i < 300 && !room.dialog().is_open(); ++i) tick();
  TEST_ASSERT_TRUE(room.dialog().is_open());
  snapshot(room, "station_train_arrived");
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, nullptr, 0));
  TEST_ASSERT_EQUAL_STRING("HUB", room.room()->name);
}

void test_observer_eye_stays_open_through_farewell_and_reentry() {
  engine::GameState state;
  set(state, "memory_3");
  set(state, "seen_observer_arrival");
  game::StoryRoom room(scenes, state, synth);
  room.start_in("OBSERVER", "from_hub");
  scenes.start(&room);
  assert_observer_eye_open(room);
  snapshot(room, "observer_solved");
  TEST_ASSERT_TRUE(room.run("observer_exit"));
  tick();
  TEST_ASSERT_TRUE(room.dialog().is_open());
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, nullptr, 0));
  assert_observer_eye_open(room);
  TEST_ASSERT_EQUAL(1, flag(state, "seen_observer_exit"));
  snapshot(room, "observer_open_after_exit");
  TEST_ASSERT_TRUE(room.start_in("OBSERVER", "from_hub"));
  assert_observer_eye_open(room);
  snapshot(room, "observer_open_after_reentry");
}

void test_g5_props_are_always_in_the_room_and_terminal_dialogue_has_no_popup() {
  engine::GameState state;
  set(state, "seen_hub_arrival");
  game::StoryRoom room(scenes, state, synth);
  TEST_ASSERT_TRUE(room.start_in("HUB", "start"));
  scenes.start(&room);
  room.player().place(240, 184);
  TEST_ASSERT_NULL(gen::img::find("images/g5_gpus"));
  image_visible(room, gen::img::images_hub_gpus, 384, 104, {0, 0, 32, 16});
  image_visible(room, gen::img::images_hub_gpus, 412, 116, {32, 0, 32, 16});
  image_visible(room, gen::img::images_hub_gpus, 372, 138, {0, 16, 32, 16});
  image_visible(room, gen::img::images_hub_gpus, 412, 144, {32, 16, 32, 16});
  set(state, "memory_1");
  const auto before = g5_area(room);
  TEST_ASSERT_TRUE(room.run("hub_terminal"));
  tick();
  TEST_ASSERT_TRUE(room.dialog().is_open());
  tick(platform::BTN_B);
  snapshot(room, "hub_g5_dialogue");
  for (int t = 0; t < 900 && room.script_running(); ++t) {
    const auto during = g5_area(room);
    TEST_ASSERT_EQUAL_UINT16_ARRAY(before.data(), during.data(), before.size());
    image_visible(room, gen::img::images_hub_gpus, 384, 104, {0, 0, 32, 16});
    image_visible(room, gen::img::images_hub_gpus, 412, 116, {32, 0, 32, 16});
    image_visible(room, gen::img::images_hub_gpus, 372, 138, {0, 16, 32, 16});
    image_visible(room, gen::img::images_hub_gpus, 412, 144, {32, 16, 32, 16});
    tick(room.dialog().is_open() ? (room.dialog().page_complete() ? platform::BTN_A : platform::BTN_B) : 0);
  }
  TEST_ASSERT_FALSE(room.script_running());
  TEST_ASSERT_EQUAL(1, flag(state, "ex_hub_terminal"));
  const auto after = g5_area(room);
  TEST_ASSERT_EQUAL_UINT16_ARRAY(before.data(), after.data(), before.size());
  snapshot(room, "hub_g5_room_props");
  set(state, "memory_2");
  set(state, "memory_3");
  image_visible(room, gen::img::images_hub_gpus, 384, 104, {0, 0, 32, 16});
  image_visible(room, gen::img::images_hub_gpus, 412, 116, {32, 0, 32, 16});
  image_visible(room, gen::img::images_hub_gpus, 372, 138, {0, 16, 32, 16});
  image_visible(room, gen::img::images_hub_gpus, 412, 144, {32, 16, 32, 16});
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_g5_props_are_always_in_the_room_and_terminal_dialogue_has_no_popup);
  RUN_TEST(test_kuromi_stays_visible_above_dialogues_and_choices_at_the_table);
  RUN_TEST(test_station_train_blocks_the_exit_and_freezes_during_pause);
  RUN_TEST(test_observer_eye_stays_open_through_farewell_and_reentry);
  return UNITY_END();
}
