#include <unity.h>

#include <cstring>
#include <vector>

#include "../support/story_harness.h"
#include "../support/script_reader.h"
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

// Targhe e poster sono interattivi da soli: i mobili su cui stavano gli adesivi non ne parlano più.
void test_polinetwork_logos_hang_on_walls_and_posters_that_answer() {
  struct Sticker {
    const char* map;
    const char* spawn;
    const char* script;
    int x, y;
    const char* shot;
  };
  const Sticker stickers[] = {
      {"HUB", "start", "hub_polinetwork", 359, 15, "polinetwork_hub"},
      {"LIBRARY", "from_hub", "library_polinetwork", 457, 239, "polinetwork_library"},
      {"STATION", "from_hub", "station_billboard", 132, 139, "polinetwork_station"},
      {"AULA", "from_hub", "aula_poster", 304, 9, "polinetwork_aula"},
      {"OBSERVER", "from_hub", "observer_polinetwork", 136, 23, "polinetwork_observer"},
  };
  for (const char* furniture : {"hub_bench", "library_cart", "observer_farore"}) {
    engine::GameState state;
    set(state, "library_bookmark");
    Reader reading(state, furniture);
    TEST_ASSERT_FALSE_MESSAGE(reading.said("PoliNetwork"), furniture);
  }
  for (const auto& sticker : stickers) {
    engine::GameState state;
    for (const char* flag : {"seen_hub_arrival", "seen_library_arrival", "seen_station_arrival", "seen_aula_arrival",
                             "seen_observer_arrival", "library_bookmark"}) set(state, flag);
    // La pioggia passa davanti al cartellone: a tempo asciutto si confrontano i pixel del logo.
    set(state, "memory_2");
    game::StoryRoom room(scenes, state, synth);
    TEST_ASSERT_TRUE(room.start_in(sticker.map, sticker.spawn));
    scenes.start(&room);
    image_visible(room, gen::img::images_polinetwork_logo_16, sticker.x, sticker.y);
    snapshot(room, sticker.shot);
    bool interactive = false;
    for (int i = 0; i < room.room()->object_count; ++i) {
      const auto& object = room.room()->objects[i];
      if (object.kind == gen::map::Kind::Interact && object.script &&
          std::strcmp(object.script, sticker.script) == 0) interactive = true;
    }
    TEST_ASSERT_TRUE_MESSAGE(interactive, sticker.script);
    Reader reading(state, sticker.script);
    TEST_ASSERT_TRUE_MESSAGE(reading.said("PoliNetwork"), sticker.script);
  }
}

void test_every_speaker_has_a_dialogue_frame_in_the_adventure() {
  struct Example {
    const char* map;
    const char* spawn;
    const char* script;
    uint16_t color;
    const char* shot;
  };
  const Example examples[] = {
      {"HUB", "start", "bia_hub_door", 0xA29F, "dialogue_bia"},
      {"LIBRARY", "from_hub", "librarian_intro", 0xD5F2, "dialogue_librarian"},
      {"STATION", "from_hub", "clockkeeper_rain", 0x5D9F, "dialogue_clockkeeper"},
      {"OBSERVER", "from_hub", "observer_who", 0x4ED5, "dialogue_observer"},
      {"STATION", "from_hub", "station_weather_terminal_again", 0x9E7F, "dialogue_system"},
      {"HUB", "start", "cat_talk_hub_1", 0xFB20, "dialogue_cat_adventure"},
  };
  for (const auto& example : examples) {
    engine::GameState state;
    for (const char* flag : {"seen_hub_arrival", "seen_library_arrival", "seen_station_arrival", "seen_observer_arrival"}) {
      set(state, flag);
    }
    game::StoryRoom room(scenes, state, synth);
    TEST_ASSERT_TRUE(room.start_in(example.map, example.spawn));
    scenes.start(&room);
    TEST_ASSERT_TRUE(room.run(example.script));
    tick();
    tick(platform::BTN_B);
    TEST_ASSERT_TRUE(room.dialog().is_open());
    const auto pixels = capture(room);
    snapshot(room, example.shot);
    const int top = engine::DialogBox::box_y(room.player().y() > 200);
    int colored = 0, yellow = 0;
    for (int y = top; y < top + 16; ++y) {
      for (int x = 12; x < 468; ++x) {
        const uint16_t color = static_cast<uint16_t>((pixels[y * 480 + x] >> 8) | (pixels[y * 480 + x] << 8));
        colored += color == example.color;
        yellow += color == 0xFFE0;
      }
    }
    TEST_ASSERT_GREATER_THAN_MESSAGE(100, colored, example.script);
    if (std::strcmp(example.script, "clockkeeper_rain") == 0) TEST_ASSERT_GREATER_THAN(10, yellow);
  }
}

void test_dialogue_frames_follow_rain_and_mana() {
  engine::GameState state;
  game::StoryRoom room(scenes, state, synth);
  TEST_ASSERT_TRUE(room.start_in("STATION", "from_hub"));
  scenes.start(&room);
  TEST_ASSERT_TRUE(room.run("station_arrival"));
  tick();
  tick(platform::BTN_B);
  TEST_ASSERT_TRUE(room.dialog().is_open());
  const auto rain = capture(room);
  snapshot(room, "dialogue_frame_rain");
  room.dialog().close();
  set(state, "seen_observer_arrival");
  TEST_ASSERT_TRUE(room.start_in("OBSERVER", "from_hub"));
  TEST_ASSERT_TRUE(room.run("observer_mana_flows"));
  for (int t = 0; t < 40 && !room.dialog().is_open(); ++t) tick();
  tick(platform::BTN_B);
  TEST_ASSERT_TRUE(room.dialog().is_open());
  const auto mana = capture(room);
  snapshot(room, "dialogue_frame_mana");
  int blue = 0, purple = 0;
  for (int y = 208; y < 216; ++y) {
    for (int x = 12; x < 468; ++x) {
      blue += rain[y * 480 + x] == 0x9F5D;
      purple += mana[y * 480 + x] == 0x9FA2;
    }
  }
  TEST_ASSERT_GREATER_THAN(100, blue);
  TEST_ASSERT_GREATER_THAN(100, purple);
}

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
  RUN_TEST(test_polinetwork_logos_hang_on_walls_and_posters_that_answer);
  RUN_TEST(test_every_speaker_has_a_dialogue_frame_in_the_adventure);
  RUN_TEST(test_dialogue_frames_follow_rain_and_mana);
  RUN_TEST(test_kuromi_stays_visible_above_dialogues_and_choices_at_the_table);
  RUN_TEST(test_station_train_blocks_the_exit_and_freezes_during_pause);
  RUN_TEST(test_observer_eye_stays_open_through_farewell_and_reentry);
  return UNITY_END();
}
