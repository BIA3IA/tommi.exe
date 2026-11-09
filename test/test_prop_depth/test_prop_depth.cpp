#include <unity.h>

#include <cstring>
#include <vector>

#include "../support/story_harness.h"
#include "engine/image.h"

using namespace harness;

namespace {
using Frame = std::vector<uint16_t>;

class Room : public game::StoryRoom {
 public:
  using StoryRoom::StoryRoom;
 protected:
  const char* follower(const char*) const override { return nullptr; }
};

void set(engine::GameState& state, const char* name) {
  for (std::size_t i = 0; i < gen::story::kFlagCount; ++i) {
    if (!std::strcmp(gen::story::kFlagNames[i].name, name)) state.flags[gen::story::kFlagNames[i].id] = true;
  }
}

void prepare(engine::GameState& state, Room& room, const char* name) {
  for (const char* flag : {"seen_hub_arrival", "seen_library_arrival", "seen_station_arrival",
                          "seen_observer_arrival", "seen_aula_arrival"}) set(state, flag);
  TEST_ASSERT_TRUE(room.start_in(name, !std::strcmp(name, "HUB") ? "start" : "from_hub"));
  scenes.start(&room);
  for (const char* actor : {"bia", "cat", "librarian", "clockkeeper", "observer", "professor"}) {
    if (auto* npc = room.find_actor(actor)) { npc->visible = false; npc->place(440, 280); }
  }
}

void hold(uint8_t buttons) {
  fake::set_buttons(buttons);
  for (int ms = 0; ms < 33; ++ms) input.poll(++now);
  input.update();
  scenes.update(input);
}

template <typename Draw>
Frame render(Draw draw, int height = 32) {
  Frame frame(480 * 320);
  LGFX_Sprite band;
  band.setColorDepth(16);
  band.createSprite(480, height);
  for (int top = 0; top < 320; top += height) {
    engine::Canvas canvas(band, top);
    canvas.fill(0);
    draw(canvas);
    std::memcpy(frame.data() + top * 480, band.getBuffer(), 480 * height * sizeof(uint16_t));
  }
  return frame;
}

void check_cover(Room& room, engine::Actor& actor, bool behind, int left = 157, int top = 244, int w = 7, int h = 16, const Frame* opacity = nullptr) {
  actor.visible = false;
  const auto empty = render([&](engine::Canvas& c) { room.draw(c); });
  actor.visible = true;
  const auto alone = render([&](engine::Canvas& c) { actor.draw(c); });
  const auto actual = render([&](engine::Canvas& c) { room.draw(c); });
  int overlap = 0;
  // Una parte opaca del mobile: deve coprire solo chi gli sta dietro.
  for (int y = top; y < top + h; ++y) {
    for (int x = left; x < left + w; ++x) {
      const int p = y * 480 + x;
      if ((opacity && !(*opacity)[p]) || !alone[p] || alone[p] == empty[p]) continue;
      ++overlap;
      TEST_ASSERT_EQUAL_HEX16(behind ? empty[p] : alone[p], actual[p]);
    }
  }
  TEST_ASSERT_GREATER_THAN_MESSAGE(2, overlap, room.room()->name);
}
}

void setUp() { input = engine::Input(); fake::set_buttons(0); }
void tearDown() {}

void test_walks_behind_tall_props_but_their_bases_still_block() {
  struct Walk { const char* room; int x, y; uint8_t key; int ticks, end_x; };
  const Walk walks[] = {
      {"HUB", 124, 260, platform::BTN_RIGHT, 20, 184},
      {"HUB", 390, 76, platform::BTN_RIGHT, 13, 429},
      {"HUB", 386, 264, platform::BTN_RIGHT, 17, 437},
      {"LIBRARY", 320, 212, platform::BTN_RIGHT, 25, 395},
      {"STATION", 88, 116, platform::BTN_LEFT, 13, 49},
      {"STATION", 112, 212, platform::BTN_LEFT, 20, 52},
      {"STATION", 104, 156, platform::BTN_RIGHT, 45, 239},
      {"STATION", 296, 208, platform::BTN_RIGHT, 22, 362},
      {"OBSERVER", 180, 176, platform::BTN_RIGHT, 30, 270},
  };
  for (const auto& walk : walks) {
    engine::GameState state;
    Room room(scenes, state, synth);
    prepare(state, room, walk.room);
    room.player().place(walk.x, walk.y);
    for (int i = 0; i < walk.ticks; ++i) hold(walk.key);
    TEST_ASSERT_EQUAL_MESSAGE(walk.end_x, room.player().x(), walk.room);
    TEST_ASSERT_EQUAL(walk.y, room.player().y());
    hold(0);
  }
  engine::GameState state;
  Room room(scenes, state, synth);
  prepare(state, room, "HUB");
  room.player().place(124, 280);
  for (int i = 0; i < 25; ++i) hold(platform::BTN_RIGHT);
  TEST_ASSERT_EQUAL(133, room.player().x());
}

void test_tree_covers_tommi_bia_and_the_cat_behind_it() {
  for (const char* who : {"tommi", "bia", "cat"}) {
    engine::GameState state;
    Room room(scenes, state, synth);
    prepare(state, room, "HUB");
    room.player().visible = false;
    auto* actor = room.find_actor(who);
    TEST_ASSERT_NOT_NULL(actor);
    actor->face(engine::Facing::Down);
    actor->place(160, 260);
    check_cover(room, *actor, true);
    snapshot(room, who);
  }
}

void test_pet_eyes_stay_behind_the_tree_with_the_cat() {
  engine::GameState state;
  Room room(scenes, state, synth);
  prepare(state, room, "HUB");
  room.player().visible = false;
  auto* cat = room.find_actor("cat");
  TEST_ASSERT_NOT_NULL(cat);
  cat->visible = true;
  cat->place(160, 272);
  TEST_ASSERT_TRUE(room.run("cat_pet_purr"));
  tick();
  check_cover(room, *cat, true);
}

void test_tree_does_not_cover_someone_in_front() {
  engine::GameState state;
  Room room(scenes, state, synth);
  prepare(state, room, "HUB");
  room.player().place(160, 296);
  check_cover(room, room.player(), false);
}

void test_furniture_covers_only_the_actors_behind_it_in_each_room() {
  struct Prop { const char* room; int x, behind, front, left, top, w, h; const gen::img::Image* image = nullptr; };
  const Prop props[] = {
      {"LIBRARY", 368, 222, 268, 352, 192, 32, 64, &gen::img::images_library_catalogue},
      {"AULA", 164, 104, 140, 156, 96, 32, 18},
      {"OBSERVER", 240, 176, 208, 216, 148, 48, 48, &gen::img::images_observer_chair},
      {"STATION", 168, 164, 196, 129, 137, 78, 38},
  };
  for (const auto& prop : props) {
    engine::GameState state;
    Room room(scenes, state, synth);
    if (!std::strcmp(prop.room, "STATION")) set(state, "memory_2");
    prepare(state, room, prop.room);
    Frame opacity;
    if (prop.image) opacity = render([&](engine::Canvas& c) {
      engine::draw_image(c, *prop.image, prop.left, prop.top);
    });
    const auto* mask = prop.image ? &opacity : nullptr;
    room.player().face(engine::Facing::Down);
    room.player().place(prop.x, prop.behind);
    check_cover(room, room.player(), true, prop.left, prop.top, prop.w, prop.h, mask);
    snapshot(room, prop.room);
    room.player().place(prop.x, prop.front);
    check_cover(room, room.player(), false, prop.left, prop.top, prop.w, prop.h, mask);
  }
}

void test_depth_compositing_is_identical_in_render_bands() {
  engine::GameState state;
  Room room(scenes, state, synth);
  prepare(state, room, "HUB");
  room.player().place(160, 260);
  const auto full = render([&](engine::Canvas& c) { room.draw(c); }, 320);
  TEST_ASSERT_TRUE(full == render([&](engine::Canvas& c) { room.draw(c); }, 32));
  TEST_ASSERT_TRUE(full == render([&](engine::Canvas& c) { room.draw(c); }, 64));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_walks_behind_tall_props_but_their_bases_still_block);
  RUN_TEST(test_tree_covers_tommi_bia_and_the_cat_behind_it);
  RUN_TEST(test_pet_eyes_stay_behind_the_tree_with_the_cat);
  RUN_TEST(test_tree_does_not_cover_someone_in_front);
  RUN_TEST(test_furniture_covers_only_the_actors_behind_it_in_each_room);
  RUN_TEST(test_depth_compositing_is_identical_in_render_bands);
  return UNITY_END();
}
