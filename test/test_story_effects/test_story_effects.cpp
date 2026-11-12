#include <unity.h>

#include "../support/story_harness.h"
#include "generated/audio.h"

using namespace harness;

namespace {
struct World {
  engine::GameState state;
  engine::Synth audio;
  game::StoryRoom room{scenes, state, audio};
  World(const char* map = "HUB", const char* spawn = "start") {
    TEST_ASSERT_TRUE(room.start_in(map, spawn));
    scenes.start(&room);
  }
};

bool audible(const uint8_t* samples, int count) {
  for (int i = 0; i < count; ++i) if (samples[i] != 128) return true;
  return false;
}
}

void setUp() {
  input = engine::Input();
  fake::clear_save();
  platform::set_led(0, 0, 0);
}
void tearDown() {}

void test_room_music_starts_and_finale_stops_it() {
  World w;
  uint8_t samples[2048];
  w.audio.fill(samples, sizeof(samples));
  TEST_ASSERT_TRUE(audible(samples, sizeof(samples)));
  TEST_ASSERT_TRUE(w.room.run("finale"));
  tick();
  w.audio.fill(samples, sizeof(samples));
  TEST_ASSERT_FALSE(audible(samples + 1024, 1024));
}

void test_each_room_plays_its_own_theme() {
  const char* rooms[][3] = {{"HUB", "start", "calm"},           {"LIBRARY", "from_hub", "library"},
                            {"STATION", "from_hub", "station"}, {"AULA", "from_hub", "aula"},
                            {"OBSERVER", "from_hub", "observer"}};
  for (const auto& room : rooms) {
    World w(room[0], room[1]);
    engine::Synth reference;
    TEST_ASSERT_TRUE(reference.play_music(gen::audio::find_music(room[2])));
    uint8_t samples[2048], expected[2048];
    w.audio.fill(samples, sizeof(samples));
    reference.fill(expected, sizeof(expected));
    TEST_ASSERT_EQUAL_UINT8_ARRAY_MESSAGE(expected, samples, sizeof(samples), room[0]);
  }
}

void test_bia_lights_purple_and_the_led_clears_after_dialogue() {
  World w;
  TEST_ASSERT_TRUE(w.room.run("bia_hub"));
  tick();
  TEST_ASSERT_EQUAL_HEX32(0xA040FF, fake::led_rgb());
  tick(platform::BTN_MENU);
  TEST_ASSERT_TRUE(w.room.paused());
  LGFX_Sprite band;
  band.setColorDepth(16);
  band.createSprite(engine::Canvas::kWidth, 32);
  engine::Canvas canvas(band, 0);
  w.room.draw(canvas);
  TEST_ASSERT_EQUAL_HEX16(0x1FA2, canvas.row(4)[462]);
  TEST_ASSERT_EQUAL_HEX32(0xA040FF, fake::led_rgb());
  tick(platform::BTN_MENU);
  const int yes = 0;
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(w.room, &yes, 1));
  TEST_ASSERT_EQUAL_HEX32(0, fake::led_rgb());
}

void test_reveal_stays_red_through_bias_lines_then_releases_the_override() {
  World w("OBSERVER", "from_hub");
  TEST_ASSERT_TRUE(w.room.run("observer_puzzle_right"));
  bool red_seen = false;
  for (int i = 0; i < 3600 && !flag(w.state, "memory_3"); ++i) {
    if (w.room.dialog().is_open()) {
      tick(w.room.dialog().page_complete() ? platform::BTN_A : platform::BTN_B);
    } else tick();
    if (!flag(w.state, "memory_3")) {
      TEST_ASSERT_EQUAL_HEX32(0xFF0000, fake::led_rgb());
      red_seen = true;
    }
  }
  TEST_ASSERT_TRUE(red_seen);
  TEST_ASSERT_EQUAL(1, flag(w.state, "memory_3"));
  TEST_ASSERT_EQUAL_HEX32(0, fake::led_rgb());
  const int yes = 0;
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(w.room, &yes, 1));
  TEST_ASSERT_EQUAL_HEX32(0, fake::led_rgb());
  TEST_ASSERT_TRUE(w.room.start_in("HUB", "start"));
  TEST_ASSERT_EQUAL_HEX32(0, fake::led_rgb());
}

// Nel finale Bia sta accanto agli occhi del gatto e ai post-it, mai sopra.
void test_finale_bia_stands_beside_the_eyes_and_the_drawings() {
  World w;
  TEST_ASSERT_TRUE(w.room.run("finale"));
  const engine::Actor* bia = w.room.find_actor("bia");
  TEST_ASSERT_NOT_NULL(bia);
  for (int t = 0; t < 3000 && !(bia->visible && w.room.dialog().is_open()); ++t) {
    const bool next = w.room.choice_menu().is_open() || (w.room.dialog().is_open() && w.room.dialog().page_complete());
    tick(next ? platform::BTN_A : 0);
    bia = w.room.find_actor("bia");
  }
  TEST_ASSERT_TRUE(bia->visible);
  snapshot(w.room, "finale_bia");
  const int left = bia->x() - bia->sheet()->anchor_x, top = bia->y() - bia->sheet()->anchor_y;
  const int right = left + bia->sheet()->frame_w;
  // occhi 176..304, post-it 128..352, kuromi 176..304; tutti sopra y 160
  TEST_ASSERT_GREATER_OR_EQUAL(352, left);
  TEST_ASSERT_LESS_OR_EQUAL(engine::Canvas::kWidth, right);
  TEST_ASSERT_GREATER_OR_EQUAL(0, top);
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_room_music_starts_and_finale_stops_it);
  RUN_TEST(test_each_room_plays_its_own_theme);
  RUN_TEST(test_bia_lights_purple_and_the_led_clears_after_dialogue);
  RUN_TEST(test_reveal_stays_red_through_bias_lines_then_releases_the_override);
  RUN_TEST(test_finale_bia_stands_beside_the_eyes_and_the_drawings);
  return UNITY_END();
}
