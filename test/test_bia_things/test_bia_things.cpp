#include <unity.h>

#include <cstring>
#include <string>
#include <vector>

#include "../support/story_harness.h"
#include "engine/save.h"
#include "game/bia_things.h"
#include "game/companion_room.h"

using namespace harness;

namespace {

void set(engine::GameState& state, const char* name, bool value = true) {
  for (std::size_t i = 0; i < gen::story::kFlagCount; ++i) {
    if (std::strcmp(gen::story::kFlagNames[i].name, name) == 0) {
      state.flags[gen::story::kFlagNames[i].id] = value;
      return;
    }
  }
  TEST_FAIL_MESSAGE(name);
}

void arrived(engine::GameState& state) {
  for (const char* f : {"bia_met", "seen_hub_arrival", "seen_library_arrival", "seen_station_arrival", "seen_aula_arrival",
                        "seen_observer_arrival"}) {
    set(state, f);
  }
}

struct Thing {
  const char* room;
  const char* label;
  const char* found;
  const char* returned;
  int left, top, width, height;
  int approach_x, approach_y;
};

const Thing kThings[] = {
    {"LIBRARY", "bia_glasses", "bia_glasses_found", "bia_glasses_returned", 154, 252, 24, 16, 166, 287},
    {"STATION", "bia_charger", "bia_charger_found", "bia_charger_returned", 104, 224, 24, 20, 116, 264},
    {"AULA", "bia_bottle", "bia_bottle_found", "bia_bottle_returned", 40, 176, 16, 18, 48, 218},
    {"OBSERVER", "bia_card", "bia_card_found", "bia_card_returned", 300, 216, 24, 16, 312, 256},
};

std::vector<uint16_t> render(engine::Scene& scene, int band_height = 32) {
  std::vector<uint16_t> frame(480 * 320);
  LGFX_Sprite band;
  band.setColorDepth(16);
  band.createSprite(480, band_height);
  for (int top = 0; top < 320; top += band_height) {
    engine::Canvas canvas(band, top);
    scene.draw(canvas);
    for (int y = top; y < top + band_height; ++y) {
      for (int x = 0; x < 480; ++x) frame[y * 480 + x] = canvas.row(y)[x];
    }
  }
  return frame;
}

std::vector<uint16_t> region(engine::Scene& scene, const Thing& thing) {
  const auto frame = render(scene);
  std::vector<uint16_t> pixels;
  for (int y = thing.top; y < thing.top + thing.height; ++y) {
    for (int x = thing.left; x < thing.left + thing.width; ++x) pixels.push_back(frame[y * 480 + x]);
  }
  return pixels;
}

void walk_to(game::StoryRoom& room, int x, int y) {
  for (int t = 0; t < 300 && (room.player().x() != x || room.player().y() != y); ++t) {
    uint8_t button = 0;
    if (room.player().x() < x) button = platform::BTN_RIGHT;
    else if (room.player().x() > x) button = platform::BTN_LEFT;
    else if (room.player().y() < y) button = platform::BTN_DOWN;
    else button = platform::BTN_UP;
    const int dx = x - room.player().x(), dy = y - room.player().y();
    if ((dx && std::abs(dx) < engine::RoomScene::kSpeed) || (!dx && std::abs(dy) < engine::RoomScene::kSpeed)) break;
    fake::set_buttons(button);
    for (int ms = 0; ms < 33; ++ms) input.poll(++now);
    input.update();
    scenes.update(input);
  }
  TEST_ASSERT_INT_WITHIN(2, x, room.player().x());
  TEST_ASSERT_INT_WITHIN(2, y, room.player().y());
  tick();
}

void approach(game::StoryRoom& room, const Thing& thing) {
  if (std::strcmp(thing.room, "LIBRARY") == 0) {
    walk_to(room, 424, 287);
    walk_to(room, thing.approach_x, 287);
  } else if (std::strcmp(thing.room, "AULA") == 0) {
    walk_to(room, 240, 286);
    walk_to(room, 48, 286);
    walk_to(room, 48, thing.approach_y);
  } else if (std::strcmp(thing.room, "OBSERVER") == 0) {
    walk_to(room, 400, 256);
    walk_to(room, thing.approach_x, 256);
  } else {
    walk_to(room, thing.approach_x, 200);
    walk_to(room, thing.approach_x, thing.approach_y);
  }
  room.player().face(engine::Facing::Up);
}

class Listener : public game::StoryRoom {
 public:
  using StoryRoom::StoryRoom;
  std::vector<std::string> lines;

 private:
  void dialogue(const engine::ScriptSpeaker*, const char*, const char* text) override { lines.emplace_back(text); }
};

std::vector<std::string> read(engine::GameState& state, const char* label) {
  Listener room(scenes, state, synth);
  TEST_ASSERT_TRUE(room.start_in("VOID", "center"));
  scenes.start(&room);
  TEST_ASSERT_TRUE(room.run(label));
  for (int t = 0; t < 100 && room.script_running(); ++t) tick();
  TEST_ASSERT_FALSE(room.script_running());
  return room.lines;
}

class ThingsScene : public engine::Scene {
 public:
  ThingsScene(const char* room, const engine::GameState& state) : room_(room), state_(state) {}
  void update(const engine::Input&) override {}
  void draw(engine::Canvas& canvas) override {
    canvas.fill(0x3945);
    game::draw_bia_things(canvas, room_, state_);
  }

 private:
  const char* room_;
  const engine::GameState& state_;
};

}  // namespace

void setUp() { input = engine::Input(); fake::clear_save(); }
void tearDown() {}

void test_rooms_snapshot() {
  const char* rooms[][2] = {{"LIBRARY", "from_hub"}, {"STATION", "from_hub"}, {"AULA", "from_hub"},
                            {"OBSERVER", "from_hub"}};
  for (auto& r : rooms) {
    engine::GameState state;
    arrived(state);
    game::StoryRoom room(scenes, state, synth);
    TEST_ASSERT_TRUE(room.start_in(r[0], r[1]));
    scenes.start(&room);
    for (int t = 0; t < 30; ++t) tick();
    char name[32];
    std::snprintf(name, sizeof(name), "things_%s", r[0]);
    snapshot(room, name);
  }
}

void test_each_item_can_be_left_then_collected_on_foot_and_disappears_from_the_room() {
  for (const Thing& thing : kThings) {
    engine::GameState state;
    arrived(state);
    // Pioggia assente: il confronto riguarda l'oggetto, non una goccia passata davanti.
    if (std::strcmp(thing.room, "STATION") == 0) set(state, "memory_2");
    game::StoryRoom room(scenes, state, synth);
    TEST_ASSERT_TRUE(room.start_in(thing.room, "from_hub"));
    scenes.start(&room);
    const int spawn_x = room.player().x(), spawn_y = room.player().y();
    const auto visible = region(room, thing);
    set(state, thing.found);
    const auto empty = region(room, thing);
    set(state, thing.found, false);
    TEST_ASSERT_TRUE_MESSAGE(visible != empty, thing.room);
    const int memory_2 = flag(state, "memory_2");

    approach(room, thing);
    tick(platform::BTN_A);
    TEST_ASSERT_TRUE_MESSAGE(room.script_running(), thing.label);
    const int leave = 1;
    TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, &leave, 1));
    TEST_ASSERT_EQUAL(0, flag(state, thing.found));
    room.player().face(engine::Facing::Up);
    tick(platform::BTN_A);
    const int take = 0;
    TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, &take, 1));
    TEST_ASSERT_EQUAL(1, flag(state, thing.found));
    TEST_ASSERT_EQUAL(0, flag(state, thing.returned));
    TEST_ASSERT_EQUAL(0, flag(state, "memory_1"));
    TEST_ASSERT_EQUAL(memory_2, flag(state, "memory_2"));
    TEST_ASSERT_EQUAL(0, flag(state, "memory_3"));
    TEST_ASSERT_EQUAL(0, flag(state, "memory_aula"));
    TEST_ASSERT_EQUAL(0, counter(state, "cat_clues"));

    room.player().place(spawn_x, spawn_y);
    TEST_ASSERT_TRUE_MESSAGE(empty == region(room, thing), thing.room);
    char name[64];
    std::snprintf(name, sizeof(name), "things_%s_collected", thing.room);
    snapshot(room, name);
    engine::GameState loaded;
    engine::SavePoint point;
    TEST_ASSERT_TRUE(engine::load_game(loaded, point));
    TEST_ASSERT_EQUAL_STRING(thing.room, point.room);
    TEST_ASSERT_EQUAL(1, flag(loaded, thing.found));
    TEST_ASSERT_EQUAL(0, flag(loaded, thing.returned));
    game::StoryRoom restarted(scenes, loaded, synth);
    TEST_ASSERT_TRUE(restarted.start_in(point.room, point.spawn));
    scenes.start(&restarted);
    TEST_ASSERT_TRUE_MESSAGE(empty == region(restarted, thing), thing.room);
  }
}

void test_talking_to_bia_returns_carried_objects_once_and_saves_them() {
  engine::GameState state;
  arrived(state);
  for (const Thing& thing : kThings) set(state, thing.found);
  game::StoryRoom room(scenes, state, synth);
  TEST_ASSERT_TRUE(room.start_in("HUB", "start"));
  scenes.start(&room);
  room.player().place(96, 160);
  room.player().face(engine::Facing::Left);
  tick(platform::BTN_A);
  const int bye = 3;
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, &bye, 1));
  for (const Thing& thing : kThings) {
    TEST_ASSERT_EQUAL(1, flag(state, thing.found));
    TEST_ASSERT_EQUAL(1, flag(state, thing.returned));
  }
  engine::GameState loaded;
  engine::SavePoint point;
  TEST_ASSERT_TRUE(engine::load_game(loaded, point));
  TEST_ASSERT_EQUAL_STRING("HUB", point.room);
  for (const Thing& thing : kThings) TEST_ASSERT_EQUAL(1, flag(loaded, thing.returned));
  TEST_ASSERT_TRUE(read(loaded, "bia_return_things").empty());
}

void test_each_memory_bia_entry_returns_an_item_before_its_usual_menu() {
  const char* labels[] = {"library_bia", "station_bia", "bia_aula", "observer_bia"};
  for (int i = 0; i < 4; ++i) {
    engine::GameState state;
    arrived(state);
    set(state, kThings[i].found);
    Listener room(scenes, state, synth);
    TEST_ASSERT_TRUE(room.start_in(kThings[i].room, "from_hub"));
    scenes.start(&room);
    TEST_ASSERT_TRUE(room.run(labels[i]));
    for (int t = 0; t < 100 && !room.choice_menu().is_open(); ++t) tick();
    TEST_ASSERT_TRUE(room.choice_menu().is_open());
    TEST_ASSERT_EQUAL(1, flag(state, kThings[i].returned));
    TEST_ASSERT_FALSE(room.lines.empty());
  }
}

void test_finale_bonus_needs_all_four_returns_not_just_collections() {
  engine::GameState state;
  TEST_ASSERT_TRUE(read(state, "bia_things_finale").empty());
  for (const Thing& thing : kThings) set(state, thing.found);
  TEST_ASSERT_TRUE(read(state, "bia_things_finale").empty());
  for (int i = 0; i < 3; ++i) set(state, kThings[i].returned);
  TEST_ASSERT_TRUE(read(state, "bia_things_finale").empty());
  set(state, kThings[3].returned);
  const auto lines = read(state, "bia_things_finale");
  TEST_ASSERT_EQUAL(3, lines.size());
  TEST_ASSERT_TRUE(lines[0].find("tutte le cose") != std::string::npos);
  TEST_ASSERT_EQUAL(0, flag(state, "companion_unlocked"));
  TEST_ASSERT_EQUAL(0, flag(state, "memory_3"));
}

void test_replay_resets_all_collections_and_returns_but_keeps_the_cat() {
  engine::GameState state;
  std::strcpy(state.cat_name, "Pixel");
  set(state, "companion_unlocked");
  for (const Thing& thing : kThings) { set(state, thing.found); set(state, thing.returned); }
  game::StoryRoom story(scenes, state, synth);
  game::CompanionRoom companion(scenes, state, synth, story);
  TEST_ASSERT_TRUE(story.start_in("HUB", "start"));
  scenes.start(&companion);
  TEST_ASSERT_TRUE(companion.run("companion_replay"));
  const int yes = 0;
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(companion, &yes, 1));
  for (int t = 0; t < 30; ++t) tick();
  for (const Thing& thing : kThings) {
    TEST_ASSERT_EQUAL(0, flag(state, thing.found));
    TEST_ASSERT_EQUAL(0, flag(state, thing.returned));
  }
  TEST_ASSERT_EQUAL_STRING("Pixel", state.cat_name);
  TEST_ASSERT_EQUAL(1, flag(state, "companion_unlocked"));
  TEST_ASSERT_EQUAL_PTR(&story, scenes.current());
}

void test_all_item_states_render_identically_in_full_frames_and_bands() {
  for (int mask = 0; mask < 16; ++mask) {
    engine::GameState state;
    for (int i = 0; i < 4; ++i) set(state, kThings[i].found, mask & (1 << i));
    for (const Thing& thing : kThings) {
      ThingsScene scene(thing.room, state);
      const auto reference = render(scene, 320);
      TEST_ASSERT_TRUE(reference == render(scene, 32));
      TEST_ASSERT_TRUE(reference == render(scene, 64));
      TEST_ASSERT_TRUE(reference == render(scene, 320));
      for (int i = 0; i < 4; ++i) {
        TEST_ASSERT_EQUAL((mask & (1 << i)) != 0, flag(state, kThings[i].found));
        TEST_ASSERT_EQUAL(0, flag(state, kThings[i].returned));
      }
    }
  }
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_rooms_snapshot);
  RUN_TEST(test_each_item_can_be_left_then_collected_on_foot_and_disappears_from_the_room);
  RUN_TEST(test_talking_to_bia_returns_carried_objects_once_and_saves_them);
  RUN_TEST(test_each_memory_bia_entry_returns_an_item_before_its_usual_menu);
  RUN_TEST(test_finale_bonus_needs_all_four_returns_not_just_collections);
  RUN_TEST(test_replay_resets_all_collections_and_returns_but_keeps_the_cat);
  RUN_TEST(test_all_item_states_render_identically_in_full_frames_and_bands);
  return UNITY_END();
}
