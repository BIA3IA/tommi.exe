#include <unity.h>

#include <algorithm>
#include <cstring>
#include <vector>

#include "../support/story_harness.h"
#include "game/library_magic.h"

using namespace harness;

namespace {

using Frame = std::vector<uint16_t>;

Frame render(const game::LibraryMagic& magic, int band_height = 32) {
  Frame result(480 * 320);
  LGFX_Sprite band;
  band.setColorDepth(16);
  band.createSprite(480, band_height);
  for (int top = 0; top < 320; top += band_height) {
    engine::Canvas canvas(band, top);
    canvas.fill(TFT_BLACK);
    magic.draw_background(canvas);
    magic.draw_foreground(canvas);
    std::copy(canvas.row(top), canvas.row(top) + 480 * band_height, result.begin() + top * 480);
  }
  return result;
}

Frame spell_area(game::StoryRoom& room) {
  Frame result;
  LGFX_Sprite band;
  band.setColorDepth(16);
  band.createSprite(480, 32);
  for (int top = 128; top < 256; top += 32) {
    engine::Canvas canvas(band, top);
    room.draw(canvas);
    for (int y = top; y < top + 32; ++y) {
      for (int x = 232; x < 268; ++x) result.push_back(canvas.row(y)[x]);
    }
  }
  return result;
}

void set(engine::GameState& state, const char* name) {
  for (std::size_t i = 0; i < gen::story::kFlagCount; ++i) {
    if (std::strcmp(gen::story::kFlagNames[i].name, name) == 0) {
      state.flags[gen::story::kFlagNames[i].id] = true;
      return;
    }
  }
  TEST_FAIL_MESSAGE(name);
}

struct World {
  engine::GameState state;
  game::StoryRoom room{scenes, state, synth};
  World() {
    set(state, "seen_library_arrival");
    TEST_ASSERT_TRUE(room.start_in("LIBRARY", "from_hub"));
    scenes.start(&room);
    room.player().place(292, 240);
    room.player().face(engine::Facing::Left);
  }
};

void open_book(World& world) {
  tick(platform::BTN_A);
  TEST_ASSERT_TRUE(world.room.script_running());
  for (int i = 0; i < 1000 && !world.room.choice_menu().is_open(); ++i) {
    tick(world.room.dialog().is_open() ? (world.room.dialog().page_complete() ? platform::BTN_A : platform::BTN_B) : 0);
  }
  TEST_ASSERT_TRUE(world.room.choice_menu().is_open());
}

void cast(World& world) {
  open_book(world);
  tick(platform::BTN_DOWN);
  TEST_ASSERT_EQUAL(1, world.room.choice_menu().selected());
  tick(platform::BTN_A);
  tick();
}

void expect_only_book_read(const engine::GameState& before, const engine::GameState& after) {
  for (std::size_t i = 0; i < gen::story::kFlagCount; ++i) {
    const auto& flag = gen::story::kFlagNames[i];
    const bool expected = std::strcmp(flag.name, "ex_library_spellbook") == 0 || before.flags[flag.id];
    TEST_ASSERT_EQUAL_MESSAGE(expected, after.flags[flag.id], flag.name);
  }
  TEST_ASSERT_EQUAL_UINT8_ARRAY(before.counters, after.counters, engine::GameState::kCounterCapacity);
  TEST_ASSERT_EQUAL_STRING(before.cat_name, after.cat_name);
}

}  // namespace

void setUp() {
  input = engine::Input();
  fake::clear_save();
}
void tearDown() {}

void test_magic_is_bounded_restartable_and_resettable() {
  game::LibraryMagic magic;
  const auto idle = render(magic);
  TEST_ASSERT_FALSE(magic.active());
  TEST_ASSERT_GREATER_THAN(0, std::count_if(idle.begin(), idle.end(), [](uint16_t pixel) { return pixel != 0; }));
  magic.start();
  const auto start = render(magic);
  TEST_ASSERT_TRUE(magic.active());
  TEST_ASSERT_TRUE(idle != start);
  for (int i = 0; i < 30; ++i) magic.update();
  TEST_ASSERT_TRUE(start != render(magic));
  magic.start();
  TEST_ASSERT_TRUE(start == render(magic));
  for (int i = 0; i < game::LibraryMagic::kDuration - 1; ++i) magic.update();
  TEST_ASSERT_TRUE(magic.active());
  magic.update();
  TEST_ASSERT_FALSE(magic.active());
  for (int i = 0; i < 10; ++i) magic.update();
  TEST_ASSERT_TRUE(idle == render(magic));
  magic.start();
  magic.reset();
  TEST_ASSERT_FALSE(magic.active());
  TEST_ASSERT_TRUE(idle == render(magic));
}

void test_book_and_paper_cat_render_identically_in_full_frame_and_bands() {
  for (int age : {0, 1, 17, 40, 71, 72, 110, 119, 120}) {
    game::LibraryMagic magic;
    magic.start();
    for (int i = 0; i < age; ++i) magic.update();
    const auto frame = render(magic, 320);
    TEST_ASSERT_TRUE(frame == render(magic, 32));
    TEST_ASSERT_TRUE(frame == render(magic, 64));
    TEST_ASSERT_TRUE(frame == render(magic, 320));
    for (int y = 0; y < 320; ++y) {
      for (int x = 0; x < 480; ++x) {
        if (frame[y * 480 + x] == 0) continue;
        TEST_ASSERT_TRUE(x >= 238 && x < 274 && y >= 156 && y < 246);
      }
    }
  }
}

void test_reading_casting_and_closing_the_book_do_not_change_puzzle_progress() {
  for (int answer : {0, 1, 2}) {
    World world;
    const auto before = world.state;
    tick(platform::BTN_A);
    TEST_ASSERT_TRUE(world.room.script_running());
    TEST_ASSERT_GREATER_OR_EQUAL(0, play(world.room, &answer, 1, "library_spellbook"));
    TEST_ASSERT_EQUAL(1, flag(world.state, "ex_library_spellbook"));
    expect_only_book_read(before, world.state);
    tick(platform::BTN_A);
    TEST_ASSERT_TRUE(world.room.script_running());
    TEST_ASSERT_GREATER_OR_EQUAL(0, play(world.room, &answer, 1));
    expect_only_book_read(before, world.state);
  }
}

void test_real_spell_pauses_resumes_expires_and_clears_when_leaving_the_room() {
  World world;
  const auto idle = spell_area(world.room);
  cast(world);
  for (int i = 0; i < 12; ++i) tick();
  const auto active = spell_area(world.room);
  TEST_ASSERT_TRUE(idle != active);
  snapshot(world.room, "library_spell_cast");
  tick(platform::BTN_MENU);
  TEST_ASSERT_TRUE(world.room.paused());
  for (int i = 0; i < 150; ++i) tick();
  tick(platform::BTN_MENU);
  TEST_ASSERT_FALSE(world.room.paused());
  TEST_ASSERT_TRUE(active == spell_area(world.room));
  for (int i = 0; i < 6; ++i) tick();
  TEST_ASSERT_TRUE(active != spell_area(world.room));
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(world.room, nullptr, 0));
  for (int i = 0; i < game::LibraryMagic::kDuration; ++i) tick();
  TEST_ASSERT_TRUE(idle == spell_area(world.room));
  cast(world);
  TEST_ASSERT_TRUE(idle != spell_area(world.room));
  TEST_ASSERT_TRUE(world.room.start_in("HUB", "start"));
  TEST_ASSERT_TRUE(world.room.start_in("LIBRARY", "from_hub"));
  world.room.player().place(292, 240);
  world.room.player().face(engine::Facing::Left);
  TEST_ASSERT_TRUE(idle == spell_area(world.room));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_magic_is_bounded_restartable_and_resettable);
  RUN_TEST(test_book_and_paper_cat_render_identically_in_full_frame_and_bands);
  RUN_TEST(test_reading_casting_and_closing_the_book_do_not_change_puzzle_progress);
  RUN_TEST(test_real_spell_pauses_resumes_expires_and_clears_when_leaving_the_room);
  return UNITY_END();
}
