#include <unity.h>

#include <algorithm>
#include <cstring>
#include <string>
#include <vector>

#include "../support/story_harness.h"
#include "engine/image.h"
#include "engine/save.h"
#include "game/hub_scenery.h"

using namespace harness;

namespace {

using Frame = std::vector<uint16_t>;

void set(engine::GameState& state, const char* name, bool value = true) {
  for (std::size_t i = 0; i < gen::story::kFlagCount; ++i) {
    if (std::strcmp(gen::story::kFlagNames[i].name, name) == 0) {
      state.flags[gen::story::kFlagNames[i].id] = value;
      return;
    }
  }
  TEST_FAIL_MESSAGE(name);
}

void ready(engine::GameState& state) {
  for (const char* name : {"seen_hub_arrival", "seen_hub_return_1", "seen_hub_return_2",
                          "seen_observer_threshold", "memory_1", "memory_2", "memory_aula", "memory_3"}) set(state, name);
}

class Transcript : public game::StoryRoom {
 public:
  using StoryRoom::StoryRoom;
  std::string said;

 private:
  void dialogue(const engine::ScriptSpeaker*, const char*, const char* text) override {
    said += text;
    said += '\n';
  }
};

template <typename Draw>
Frame render(Draw draw, int band_height = 32) {
  Frame result(480 * 320);
  LGFX_Sprite band;
  band.setColorDepth(16);
  band.createSprite(480, band_height);
  for (int top = 0; top < 320; top += band_height) {
    engine::Canvas canvas(band, top);
    canvas.fill(TFT_BLACK);
    draw(canvas);
    for (int y = top; y < top + band_height; ++y) {
      std::copy(canvas.row(y), canvas.row(y) + 480, result.begin() + y * 480);
    }
  }
  return result;
}

Frame room_frame(game::StoryRoom& room) {
  return render([&](engine::Canvas& canvas) { room.draw(canvas); });
}

void finish(game::StoryRoom& room) {
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, nullptr, 0));
}

}  // namespace

void setUp() {
  input = engine::Input();
  fake::clear_save();
}
void tearDown() {}

void test_apparition_needs_all_four_memories() {
  for (int mask = 0; mask < 16; ++mask) {
    engine::GameState state;
    const char* names[] = {"memory_1", "memory_2", "memory_aula", "memory_3"};
    for (int i = 0; i < 4; ++i) set(state, names[i], mask & (1 << i));
    Transcript room(scenes, state, synth);
    TEST_ASSERT_TRUE(room.start_in("HUB", "start"));
    scenes.start(&room);
    TEST_ASSERT_TRUE(room.run("hub_apparition"));
    finish(room);
    TEST_ASSERT_EQUAL(mask == 15, flag(state, "seen_hub_apparition"));
    TEST_ASSERT_EQUAL(mask == 15, room.said.find("anello di luce dorata") != std::string::npos);
  }
}

void test_return_from_observer_plays_once_even_when_bia_is_catching_up_and_survives_reload() {
  engine::GameState state;
  ready(state);
  set(state, "bia_met");
  set(state, "bia_following");
  set(state, "bia_catching_up");
  Transcript room(scenes, state, synth);
  TEST_ASSERT_TRUE(room.start_in("HUB", "from_observer"));
  scenes.start(&room);
  for (int i = 0; i < 150 && !flag(state, "seen_hub_apparition"); ++i) tick();
  TEST_ASSERT_TRUE(flag(state, "seen_hub_apparition"));
  finish(room);
  TEST_ASSERT_NOT_EQUAL(std::string::npos, room.said.find("Questo non era nel copione."));
  const std::string first = room.said;
  for (int i = 0; i < 150; ++i) tick();
  TEST_ASSERT_EQUAL_STRING(first.c_str(), room.said.c_str());

  engine::GameState loaded;
  engine::SavePoint point;
  TEST_ASSERT_TRUE(engine::load_game(loaded, point));
  TEST_ASSERT_EQUAL(1, flag(loaded, "seen_hub_apparition"));
  Transcript restarted(scenes, loaded, synth);
  TEST_ASSERT_TRUE(restarted.start_in(point.room, point.spawn));
  scenes.start(&restarted);
  for (int i = 0; i < 150; ++i) tick();
  TEST_ASSERT_FALSE(restarted.script_running());
  TEST_ASSERT_EQUAL_STRING("", restarted.said.c_str());
}

void test_ring_and_tree_stop_during_pause_and_ring_clears_after_the_scene() {
  engine::GameState state;
  ready(state);
  game::StoryRoom room(scenes, state, synth);
  TEST_ASSERT_TRUE(room.start_in("HUB", "start"));
  scenes.start(&room);
  TEST_ASSERT_TRUE(room.run("hub_apparition"));
  for (int i = 0; i < 48; ++i) tick();
  const Frame lit = room_frame(room);
  snapshot(room, "hub_ring_peak");
  tick(platform::BTN_MENU);
  TEST_ASSERT_TRUE(room.paused());
  for (int i = 0; i < 120; ++i) tick();
  tick(platform::BTN_MENU);
  TEST_ASSERT_FALSE(room.paused());
  TEST_ASSERT_TRUE(lit == room_frame(room));
  for (int i = 0; i < 30 && !room.dialog().is_open(); ++i) tick();
  TEST_ASSERT_TRUE(room.dialog().is_open());
  const auto narrated = room_frame(room);
  for (int y = 26; y < 38; ++y) {
    for (int x = 394; x < 406; ++x) TEST_ASSERT_EQUAL_HEX16(lit[y * 480 + x], narrated[y * 480 + x]);
  }
  tick(platform::BTN_B);
  snapshot(room, "hub_ring_dialogue");
  finish(room);
  for (int i = 0; i < 60; ++i) tick();
  snapshot(room, "hub_ring_finished");
  TEST_ASSERT_FALSE(lit == room_frame(room));
  TEST_ASSERT_FALSE(room.script_running());
}

void test_second_post_memory_mirror_reading_is_halloween_once_and_saved() {
  engine::GameState state;
  set(state, "seen_hub_arrival");
  set(state, "memory_1");
  Transcript room(scenes, state, synth);
  TEST_ASSERT_TRUE(room.start_in("HUB", "start"));
  scenes.start(&room);
  TEST_ASSERT_TRUE(room.run("hub_mirror"));
  finish(room);
  TEST_ASSERT_NOT_EQUAL(std::string::npos, room.said.find("orecchie a punta"));
  TEST_ASSERT_EQUAL(0, flag(state, "seen_mirror_halloween"));
  room.said.clear();
  TEST_ASSERT_TRUE(room.run("hub_mirror"));
  finish(room);
  TEST_ASSERT_NOT_EQUAL(std::string::npos, room.said.find("31 OTTOBRE"));
  TEST_ASSERT_EQUAL(1, flag(state, "seen_mirror_halloween"));
  engine::GameState loaded;
  engine::SavePoint point;
  TEST_ASSERT_TRUE(engine::load_game(loaded, point));
  TEST_ASSERT_EQUAL(1, flag(loaded, "seen_mirror_halloween"));
  Transcript restarted(scenes, loaded, synth);
  TEST_ASSERT_TRUE(restarted.start_in(point.room, point.spawn));
  scenes.start(&restarted);
  TEST_ASSERT_TRUE(restarted.run("hub_mirror"));
  finish(restarted);
  TEST_ASSERT_EQUAL(std::string::npos, restarted.said.find("31 OTTOBRE"));
  TEST_ASSERT_NOT_EQUAL(std::string::npos, restarted.said.find("orecchie a punta"));
}

void test_tree_is_reachable_and_solid_and_mirror_art_stays_in_the_glass() {
  engine::GameState state;
  set(state, "seen_hub_arrival");
  Transcript room(scenes, state, synth);
  TEST_ASSERT_TRUE(room.start_in("HUB", "start"));
  scenes.start(&room);
  room.player().place(192, 260);
  room.player().face(engine::Facing::Left);
  tick(platform::BTN_A);
  finish(room);
  TEST_ASSERT_NOT_EQUAL(std::string::npos, room.said.find("cubetto saldato a mano"));
  const auto* map = room.room();
  bool wall_found = false;
  for (int i = 0; i < map->object_count; ++i) {
    const auto& object = map->objects[i];
    if (object.kind != gen::map::Kind::Wall || std::strcmp(object.name, "tree_collision")) continue;
    wall_found = true;
    TEST_ASSERT_EQUAL(game::kHubTreeX, object.x);
    TEST_ASSERT_EQUAL(game::kHubTreeBaseY, object.y);
    TEST_ASSERT_EQUAL(game::kHubTreeW, object.w);
    TEST_ASSERT_EQUAL(game::kHubTreeBaseH, object.h);
  }
  TEST_ASSERT_TRUE(wall_found);
  const auto plain = render([](engine::Canvas& c) {
    game::draw_hub_background(c, true, false, false, false);
    game::draw_hub_objects(c, 0, 321);
  });
  const auto skull = render([](engine::Canvas& c) {
    game::draw_hub_background(c, true, false, false, false);
    game::draw_hub_objects(c, 0, 321);
    game::draw_mirror_halloween(c);
  });
  int changed = 0;
  for (int y = 0; y < 320; ++y) {
    for (int x = 0; x < 480; ++x) {
      if (plain[y * 480 + x] == skull[y * 480 + x]) continue;
      TEST_ASSERT_TRUE(x >= 384 && x < 416 && y >= 16 && y < 48);
      ++changed;
    }
  }
  TEST_ASSERT_GREATER_THAN(50, changed);
}

void test_halloween_is_visible_during_its_dialogue_and_clears_afterwards() {
  engine::GameState state;
  set(state, "seen_hub_arrival");
  set(state, "memory_1");
  set(state, "ex_hub_mirror");
  game::StoryRoom room(scenes, state, synth);
  TEST_ASSERT_TRUE(room.start_in("HUB", "start"));
  scenes.start(&room);
  const auto before = room_frame(room);
  TEST_ASSERT_TRUE(room.run("hub_mirror"));
  for (int i = 0; i < 10 && !room.dialog().is_open(); ++i) tick();
  TEST_ASSERT_TRUE(room.dialog().is_open());
  const auto reflection = room_frame(room);
  const auto expected = render([](engine::Canvas& c) {
    game::draw_hub_background(c, true, false, false, false);
    game::draw_hub_objects(c, 0, 321);
    game::draw_mirror_halloween(c);
  });
  for (int y = 16; y < 48; ++y) {
    for (int x = 384; x < 416; ++x) TEST_ASSERT_EQUAL_HEX16(expected[y * 480 + x], reflection[y * 480 + x]);
  }
  tick(platform::BTN_B);
  snapshot(room, "hub_halloween");
  int changed = 0;
  for (int y = 16; y < 48; ++y) {
    for (int x = 384; x < 416; ++x) changed += before[y * 480 + x] != reflection[y * 480 + x];
  }
  TEST_ASSERT_GREATER_THAN(50, changed);
  finish(room);
  tick();
  const auto after = room_frame(room);
  for (int y = 16; y < 48; ++y) {
    for (int x = 384; x < 416; ++x) TEST_ASSERT_EQUAL_HEX16(before[y * 480 + x], after[y * 480 + x]);
  }
}

void test_all_effect_levels_are_pure_and_identical_in_full_and_banded_rendering() {
  for (int level : {0, 1, 64, 96, 128, 192, 256}) {
    for (uint32_t time : {0u, 33u, 1000u}) {
      const auto draw = [=](engine::Canvas& c) {
        game::draw_hub_background(c, true, true, true, true, true);
        game::draw_hub_objects(c, 0, 321, time);
        game::draw_hub_ring(c, level, time);
      };
      const Frame whole = render(draw, 320);
      TEST_ASSERT_TRUE(whole == render(draw, 32));
      TEST_ASSERT_TRUE(whole == render(draw, 64));
      TEST_ASSERT_TRUE(whole == render(draw, 320));
    }
  }
  const auto skull = [](engine::Canvas& c) {
    game::draw_hub_background(c, true, true, false, false, false);
    game::draw_hub_objects(c, 0, 321, 42);
    game::draw_mirror_halloween(c);
  };
  TEST_ASSERT_TRUE(render(skull, 320) == render(skull, 32));
  TEST_ASSERT_TRUE(render(skull, 320) == render(skull, 64));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_apparition_needs_all_four_memories);
  RUN_TEST(test_return_from_observer_plays_once_even_when_bia_is_catching_up_and_survives_reload);
  RUN_TEST(test_ring_and_tree_stop_during_pause_and_ring_clears_after_the_scene);
  RUN_TEST(test_second_post_memory_mirror_reading_is_halloween_once_and_saved);
  RUN_TEST(test_tree_is_reachable_and_solid_and_mirror_art_stays_in_the_glass);
  RUN_TEST(test_halloween_is_visible_during_its_dialogue_and_clears_afterwards);
  RUN_TEST(test_all_effect_levels_are_pure_and_identical_in_full_and_banded_rendering);
  return UNITY_END();
}
