#include <unity.h>

#include <utility>

#include "../support/story_harness.h"

using namespace harness;

namespace {

struct Prop {
  const char* name;
  int x, y, w, h;
  engine::Facing approach;
};

// Impronte dei mobili, comprese le piccole cose che prima sembravano calpestabili.
const Prop props[] = {
    {"panca", 32, 64, 64, 32, engine::Facing::Up},
    {"cuscino", 96, 64, 32, 32, engine::Facing::Up},
    {"ciotola", 128, 64, 32, 32, engine::Facing::Up},
    {"scrivania con monitor e tastiera", 304, 48, 64, 40, engine::Facing::Up},
    {"tower G5", 384, 80, 32, 48, engine::Facing::Left},
    {"quattro GPU", 352, 128, 64, 32, engine::Facing::Left},
    {"tastiera e ciabatta a terra", 48, 256, 64, 24, engine::Facing::Down},
    {"vaso della pianta", 416, 256, 32, 32, engine::Facing::Right},
    {"porta finale alta", 216, 0, 48, 80, engine::Facing::Up},
};

void set(engine::GameState& state, const char* name) {
  for (std::size_t i = 0; i < gen::story::kFlagCount; ++i) {
    if (std::strcmp(gen::story::kFlagNames[i].name, name) == 0) {
      state.flags[gen::story::kFlagNames[i].id] = true;
      return;
    }
  }
  TEST_FAIL_MESSAGE(name);
}

void hold(uint8_t buttons) {
  fake::set_buttons(buttons);
  for (int ms = 0; ms < 33; ++ms) input.poll(++now);
  input.update();
  scenes.update(input);
}

}  // namespace

void setUp() { input = engine::Input(); fake::set_buttons(0); }
void tearDown() {}

void test_every_solid_looking_floor_prop_blocks_the_actual_player_feet() {
  for (const auto& prop : props) {
    engine::GameState state;
    set(state, "seen_hub_arrival");
    game::StoryRoom room(scenes, state, synth);
    TEST_ASSERT_TRUE(room.start_in("HUB", "start"));
    scenes.start(&room);
    int x = prop.x + prop.w / 2;
    int y = prop.y + prop.h / 2;
    uint8_t button = 0;
    switch (prop.approach) {
      case engine::Facing::Up: y = prop.y + prop.h + 12; button = platform::BTN_UP; break;
      case engine::Facing::Down: y = prop.y - 12; button = platform::BTN_DOWN; break;
      case engine::Facing::Left: x = prop.x + prop.w + 12; button = platform::BTN_LEFT; break;
      case engine::Facing::Right: x = prop.x - 12; button = platform::BTN_RIGHT; break;
    }
    room.player().place(x, y);
    for (int t = 0; t < 20; ++t) hold(button);
    switch (prop.approach) {
      case engine::Facing::Up:
        TEST_ASSERT_INT_WITHIN_MESSAGE(2, prop.y + prop.h + 10, room.player().y(), prop.name); break;
      case engine::Facing::Down:
        TEST_ASSERT_INT_WITHIN_MESSAGE(2, prop.y, room.player().y(), prop.name); break;
      case engine::Facing::Left:
        TEST_ASSERT_INT_WITHIN_MESSAGE(2, prop.x + prop.w + 10, room.player().x(), prop.name); break;
      case engine::Facing::Right:
        TEST_ASSERT_INT_WITHIN_MESSAGE(2, prop.x - 10, room.player().x(), prop.name); break;
    }
  }
}

void test_every_pixel_of_the_listed_prop_footprints_has_map_collision() {
  const auto* map = gen::map::find("HUB");
  TEST_ASSERT_NOT_NULL(map);
  for (const auto& prop : props) {
    for (int y = prop.y; y < prop.y + prop.h; ++y) {
      for (int x = prop.x; x < prop.x + prop.w; ++x) {
        bool solid = map->solid[y / 32 * 15 + x / 32];
        for (int i = 0; i < map->object_count && !solid; ++i) {
          const auto& wall = map->objects[i];
          if (wall.kind == gen::map::Kind::Wall && x >= wall.x && x < wall.x + wall.w &&
              y >= wall.y && y < wall.y + wall.h) solid = true;
        }
        TEST_ASSERT_TRUE_MESSAGE(solid, prop.name);
      }
    }
  }
}

void test_all_three_interactive_openings_stop_walking_and_answer_with_a() {
  struct Passage { int x, y; uint8_t button; engine::Facing facing; };
  const Passage passages[] = {
      {424, 200, platform::BTN_RIGHT, engine::Facing::Right},
      {240, 276, platform::BTN_DOWN, engine::Facing::Down},
      {176, 88, platform::BTN_UP, engine::Facing::Up},
  };
  for (bool unlocked : {false, true}) {
    for (const auto& passage : passages) {
      engine::GameState state;
      for (const char* f : {"seen_hub_arrival", "seen_hub_return_1", "seen_hub_return_2",
                            "seen_observer_threshold", "seen_aula_arrival", "seen_station_arrival",
                            "seen_observer_arrival"}) set(state, f);
      if (unlocked) for (const char* f : {"memory_1", "memory_2", "memory_aula"}) set(state, f);
      game::StoryRoom room(scenes, state, synth);
      TEST_ASSERT_TRUE(room.start_in("HUB", "start"));
      scenes.start(&room);
      room.player().place(passage.x, passage.y);
      for (int t = 0; t < 15; ++t) hold(passage.button);
      TEST_ASSERT_EQUAL_STRING("HUB", room.room()->name);
      TEST_ASSERT_FALSE(room.script_running());
      room.player().face(passage.facing);
      tick(platform::BTN_A);
      TEST_ASSERT_TRUE(room.script_running());
      TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, nullptr, 0));
      TEST_ASSERT_EQUAL(unlocked, std::strcmp("HUB", room.room()->name) != 0);
    }
  }
}

void test_terminal_and_wall_mirror_answer_from_free_floor() {
  engine::GameState state;
  set(state, "seen_hub_arrival");
  game::StoryRoom room(scenes, state, synth);
  TEST_ASSERT_TRUE(room.start_in("HUB", "start"));
  scenes.start(&room);
  for (const auto& point : {std::pair<int, int>{336, 108}, {400, 76}}) {
    room.player().place(point.first, point.second);
    room.player().face(engine::Facing::Up);
    tick(platform::BTN_A);
    TEST_ASSERT_TRUE(room.script_running());
    TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, nullptr, 0));
  }
}

void test_west_exit_changes_room_before_tommi_clips_offscreen() {
  engine::GameState state;
  set(state, "seen_hub_arrival");
  game::StoryRoom room(scenes, state, synth);
  TEST_ASSERT_TRUE(room.start_in("HUB", "from_library"));
  scenes.start(&room);
  for (int i = 0; i < 60 && std::strcmp(room.room()->name, "HUB") == 0; ++i) {
    TEST_ASSERT_GREATER_OR_EQUAL(0, room.player().x() - room.player().sheet()->anchor_x);
    hold(platform::BTN_LEFT);
  }
  TEST_ASSERT_EQUAL_STRING("LIBRARY", room.room()->name);
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_every_solid_looking_floor_prop_blocks_the_actual_player_feet);
  RUN_TEST(test_every_pixel_of_the_listed_prop_footprints_has_map_collision);
  RUN_TEST(test_all_three_interactive_openings_stop_walking_and_answer_with_a);
  RUN_TEST(test_terminal_and_wall_mirror_answer_from_free_floor);
  RUN_TEST(test_west_exit_changes_room_before_tommi_clips_offscreen);
  return UNITY_END();
}
