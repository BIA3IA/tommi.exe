#include <unity.h>

#include <string>
#include <utility>

#include "../support/story_harness.h"

using namespace harness;

namespace {

bool feet_on_wall(const gen::map::Room& room, const engine::Actor& actor) {
  const int x0 = actor.x() - 14, x1 = actor.x() + 14;
  const int y0 = actor.y() - 12, y1 = actor.y();
  if (x0 < 0 || y0 < 0 || x1 > 480 || y1 > 320) return true;
  for (int cy = y0 / 32; cy <= (y1 - 1) / 32; ++cy) {
    for (int cx = x0 / 32; cx <= (x1 - 1) / 32; ++cx) {
      if (room.solid[cy * gen::map::kWidth + cx]) return true;
    }
  }
  for (int i = 0; i < room.object_count; ++i) {
    const auto& object = room.objects[i];
    if (object.kind == gen::map::Kind::Wall && x0 < object.x + object.w && object.x < x1 &&
        y0 < object.y + object.h && object.y < y1) return true;
  }
  return false;
}

void advance_without_hitting_furniture(game::StoryRoom& room, engine::Actor& bia) {
  for (int t = 0; t < 1500; ++t) {
    if (room.dialog().is_open()) {
      tick(room.dialog().page_complete() ? platform::BTN_A : platform::BTN_B);
    } else {
      tick();
    }
    TEST_ASSERT_FALSE_MESSAGE(feet_on_wall(*room.room(), bia), room.room()->name);
    if (!room.script_running() && !room.walking() && !room.dialog().is_open()) return;
  }
  TEST_FAIL_MESSAGE("La camminata o la scena non terminano");
}

}  // namespace

void setUp() {
  input = engine::Input();
  fake::clear_save();
}
void tearDown() {}

void test_aula_memory_walks_between_rows_instead_of_across_desks() {
  for (const auto& origin : {std::pair<int, int>{48, 176}, {48, 280}, {264, 280}}) {
    engine::GameState state;
    set(state, "seen_aula_arrival");
    set(state, "aula_sequence_done");
    game::StoryRoom room(scenes, state, synth);
    TEST_ASSERT_TRUE(room.start_in("AULA", "from_hub"));
    scenes.start(&room);
    engine::Actor* bia = room.find_actor("bia");
    TEST_ASSERT_NOT_NULL(bia);
    bia->place(origin.first, origin.second);
    room.player().place(352, 240);
    room.player().face(engine::Facing::Up);
    TEST_ASSERT_TRUE(room.run("aula_memory"));
    advance_without_hitting_furniture(room, *bia);
    TEST_ASSERT_EQUAL(1, flag(state, "memory_aula"));
    TEST_ASSERT_EQUAL(324, bia->x());
    TEST_ASSERT_EQUAL(240, bia->y());
  }
}

void test_scripted_walk_rejects_an_arrival_inside_a_desk() {
  engine::GameState state;
  set(state, "seen_aula_arrival");
  game::StoryRoom room(scenes, state, synth);
  TEST_ASSERT_TRUE(room.start_in("AULA", "from_hub"));
  scenes.start(&room);
  engine::Actor* bia = room.find_actor("bia");
  bia->place(48, 280);
  TEST_ASSERT_FALSE(room.walk("bia", 320, 210));
  TEST_ASSERT_FALSE(room.walking());
  TEST_ASSERT_EQUAL(48, bia->x());
  TEST_ASSERT_EQUAL(280, bia->y());
}

void test_scripted_walk_can_use_a_clear_approach_in_other_memory_rooms() {
  for (const char* name : {"LIBRARY", "STATION", "OBSERVER"}) {
    engine::GameState state;
    game::StoryRoom room(scenes, state, synth);
    TEST_ASSERT_TRUE(room.start_in(name, "from_hub"));
    scenes.start(&room);
    engine::Actor* bia = room.find_actor("bia");
    TEST_ASSERT_NOT_NULL(bia);
    const int x = bia->x(), y = bia->y();
    TEST_ASSERT_TRUE(room.walk("bia", x, y + 8));
    for (int t = 0; t < 100 && room.walking(); ++t) {
      tick();
      TEST_ASSERT_FALSE_MESSAGE(feet_on_wall(*room.room(), *bia), name);
    }
    TEST_ASSERT_FALSE(room.walking());
    TEST_ASSERT_EQUAL(x, bia->x());
    TEST_ASSERT_EQUAL(y + 8, bia->y());
  }
}

void test_station_follower_spawn_clears_the_bench_with_her_own_feet() {
  engine::GameState state;
  set(state, "bia_met");
  set(state, "bia_following");
  set(state, "seen_station_arrival");
  set(state, "memory_2");
  game::StoryRoom room(scenes, state, synth);
  TEST_ASSERT_TRUE(room.start_in("STATION", "from_hub"));
  scenes.start(&room);
  const engine::Actor* bia = room.find_actor("bia");
  TEST_ASSERT_NOT_NULL(bia);
  TEST_ASSERT_FALSE(feet_on_wall(*room.room(), *bia));
  TEST_ASSERT_TRUE(bia->x() != room.player().x() || bia->y() != room.player().y());
}

// Bia gira intorno all'osservatore invece di passargli attraverso, da qualunque lato arrivi.
void test_bia_walks_around_the_observer() {
  const std::pair<int, int> targets[] = {{352, 96}, {380, 124}, {336, 160}, {420, 124}, {372, 150}, {336, 84}};
  for (const auto& target : targets) {
    engine::GameState state;
    game::StoryRoom room(scenes, state, synth);
    TEST_ASSERT_TRUE(room.start_in("OBSERVER", "from_hub"));
    scenes.start(&room);
    engine::Actor* bia = room.find_actor("bia");
    const engine::Actor* eye = room.find_actor("observer");
    TEST_ASSERT_NOT_NULL(bia);
    TEST_ASSERT_NOT_NULL(eye);
    room.player().place(440, 260);
    TEST_ASSERT_TRUE_MESSAGE(room.walk("bia", target.first, target.second), std::to_string(target.first * 1000 + target.second).c_str());
    for (int t = 0; t < 600 && room.walking(); ++t) {
      tick();
      const bool overlap = std::abs(bia->x() - eye->x()) < 28 && std::abs(bia->y() - eye->y()) < 12;
      char message[64];
      std::snprintf(message, sizeof(message), "Bia dentro l'osservatore in (%d, %d)", bia->x(), bia->y());
      TEST_ASSERT_FALSE_MESSAGE(overlap, message);
    }
    TEST_ASSERT_FALSE(room.walking());
  }
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_aula_memory_walks_between_rows_instead_of_across_desks);
  RUN_TEST(test_scripted_walk_rejects_an_arrival_inside_a_desk);
  RUN_TEST(test_scripted_walk_can_use_a_clear_approach_in_other_memory_rooms);
  RUN_TEST(test_station_follower_spawn_clears_the_bench_with_her_own_feet);
  RUN_TEST(test_bia_walks_around_the_observer);
  return UNITY_END();
}
