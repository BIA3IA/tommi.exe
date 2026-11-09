#include <unity.h>

#include <cstdio>
#include <cstdlib>
#include <utility>
#include <vector>

#include "game/aula_scenery.h"
#include "../support/story_harness.h"

namespace {

using Frame = std::vector<uint16_t>;

Frame render(const game::AulaState& state, int band_height = 32) {
  Frame frame(engine::Canvas::kWidth * engine::Canvas::kHeight);
  LGFX_Sprite band;
  band.setColorDepth(16);
  band.createSprite(engine::Canvas::kWidth, band_height);
  for (int top = 0; top < engine::Canvas::kHeight; top += band_height) {
    engine::Canvas canvas(band, top);
    game::draw_aula_background(canvas);
    game::draw_aula_objects(canvas, 0, 321, state);
    for (int y = top; y < top + band_height; ++y) {
      for (int x = 0; x < engine::Canvas::kWidth; ++x) frame[y * engine::Canvas::kWidth + x] = canvas.row(y)[x];
    }
  }
  return frame;
}

void snapshot(const Frame& frame, const char* name) {
  const char* directory = std::getenv("TOMMI_FRAMES");
  if (!directory) return;
  char path[256];
  std::snprintf(path, sizeof(path), "%s/%s.ppm", directory, name);
  FILE* file = std::fopen(path, "wb");
  TEST_ASSERT_NOT_NULL(file);
  std::fprintf(file, "P6\n480 320\n255\n");
  for (uint16_t pixel : frame) {
    const uint16_t value = (pixel >> 8) | (pixel << 8);
    const unsigned char rgb[] = {static_cast<unsigned char>((value >> 11) << 3),
                                 static_cast<unsigned char>(((value >> 5) & 63) << 2),
                                 static_cast<unsigned char>((value & 31) << 3)};
    std::fwrite(rgb, 1, sizeof(rgb), file);
  }
  std::fclose(file);
}

void walk_to(game::StoryRoom& room, int x, int y) {
  using namespace harness;
  for (int i = 0; i < 200 && (std::abs(room.player().x() - x) > 1 || std::abs(room.player().y() - y) > 1); ++i) {
    uint8_t button;
    if (room.player().x() < x - 1) button = platform::BTN_RIGHT;
    else if (room.player().x() > x + 1) button = platform::BTN_LEFT;
    else if (room.player().y() < y) button = platform::BTN_DOWN;
    else button = platform::BTN_UP;
    fake::set_buttons(button);
    for (int ms = 0; ms < 33; ++ms) input.poll(++now);
    input.update();
    scenes.update(input);
  }
  TEST_ASSERT_INT_WITHIN(1, x, room.player().x());
  TEST_ASSERT_INT_WITHIN(1, y, room.player().y());
  tick();
}

}  // namespace

void setUp() {
  harness::input = engine::Input();
  harness::fake::clear_save();
}
void tearDown() {}

void test_each_pc_changes_only_its_own_monitor_screen() {
  const auto off = render(game::AulaState{});
  for (int i = 0; i < 8; ++i) {
    game::AulaState state;
    state.pc_on[i] = true;
    const auto on = render(state);
    int changed = 0;
    const int sx = i % 2 ? 294 : 158;
    const int sy = 96 + (i / 2) * 48 + 2;
    for (int y = 0; y < 320; ++y) {
      for (int x = 0; x < 480; ++x) {
        if (off[y * 480 + x] == on[y * 480 + x]) continue;
        TEST_ASSERT_TRUE(x >= sx && x < sx + 28 && y >= sy && y < sy + 5);
        ++changed;
      }
    }
    TEST_ASSERT_EQUAL(28 * 5, changed);
    TEST_ASSERT_TRUE(on == render(state));
  }
  snapshot(off, "aula_scenery_off");
  game::AulaState on;
  on.pc_on.fill(true);
  snapshot(render(on), "aula_scenery_on");
}

void test_rendering_is_pure_and_identical_across_band_sizes() {
  for (int mask = 0; mask < 256; ++mask) {
    game::AulaState state;
    for (int i = 0; i < 8; ++i) state.pc_on[i] = mask & (1 << i);
    const auto reference = render(state, 320);
    TEST_ASSERT_TRUE(reference == render(state, 32));
    TEST_ASSERT_TRUE(reference == render(state, 64));
  }
}

void test_floor_passage_reaches_the_back_door_and_central_aisle_is_clear() {
  const auto frame = render(game::AulaState{});
  TEST_ASSERT_EQUAL_HEX16(frame[280 * 480 + 240], frame[310 * 480 + 240]);
  TEST_ASSERT_EQUAL_HEX16(frame[121 * 480 + 240], frame[169 * 480 + 240]);
}

void test_row_marks_match_across_the_aisle_and_have_distinct_silhouettes() {
  const auto frame = render(game::AulaState{});
  Frame shapes[4];
  for (int row = 0; row < 4; ++row) {
    const int y = 105 + row * 48;
    for (int dy = 0; dy < 9; ++dy) {
      for (int dx = 0; dx < 9; ++dx) {
        const auto left = frame[(y + dy) * 480 + 159 + dx];
        const auto right = frame[(y + dy) * 480 + 295 + dx];
        TEST_ASSERT_EQUAL_HEX16(left, right);
        shapes[row].push_back(left);
      }
    }
    // Every silhouette reaches all nine rows and its full width.
    const auto ink = frame[(y + 4) * 480 + 163];
    for (int dy = 0; dy < 9; ++dy) {
      bool visible = false;
      for (int dx = 0; dx < 9; ++dx) visible |= shapes[row][dy * 9 + dx] == ink;
      TEST_ASSERT_TRUE(visible);
    }
    bool full_width = false;
    for (int dy = 0; dy < 9; ++dy) {
      full_width |= shapes[row][dy * 9] == ink && shapes[row][dy * 9 + 8] == ink;
    }
    TEST_ASSERT_TRUE(full_width);
    for (int other = 0; other < row; ++other) TEST_ASSERT_TRUE(shapes[row] != shapes[other]);
  }
}

void test_hollow_and_filled_dots_remain_legible_with_all_monitors_on_or_off() {
  for (bool powered : {false, true}) {
    game::AulaState state;
    state.pc_on.fill(powered);
    const auto frame = render(state);
    for (int row = 0; row < 4; ++row) {
      const int y = 105 + row * 48;
      const int hollow_x = row < 2 ? 175 : 311;
      const int filled_x = row < 2 ? 311 : 175;
      const auto ink = frame[y * 480 + hollow_x + 4];
      TEST_ASSERT_EQUAL_HEX16(ink, frame[y * 480 + filled_x + 4]);
      TEST_ASSERT_EQUAL_HEX16(ink, frame[(y + 4) * 480 + filled_x + 4]);
      TEST_ASSERT_NOT_EQUAL(ink, frame[(y + 4) * 480 + hollow_x + 4]);
      TEST_ASSERT_EQUAL_HEX16(ink, frame[(y + 4) * 480 + hollow_x]);
      TEST_ASSERT_EQUAL_HEX16(ink, frame[(y + 4) * 480 + hollow_x + 8]);
    }
    // The slide repeats the relation with the same hollow/filled distinction.
    TEST_ASSERT_NOT_EQUAL(frame[25 * 480 + 214], frame[29 * 480 + 214]);
    TEST_ASSERT_EQUAL_HEX16(frame[25 * 480 + 256], frame[29 * 480 + 256]);
  }
}

void test_three_separate_workstations_per_bank_keep_only_the_marked_pc_powered() {
  const auto off = render(game::AulaState{});
  game::AulaState powered;
  powered.pc_on.fill(true);
  const auto on = render(powered);
  int screens = 0;
  int lit = 0;
  for (int row = 0; row < 4; ++row) {
    for (int side = 0; side < 2; ++side) {
      const int bank = side ? 288 : 64;
      const int y = 96 + row * 48;
      for (int place = 0; place < 3; ++place) {
        const int x = bank + place * 44;
        const auto dark = off[(y + 4) * 480 + x + 20];
        const auto casing = off[(y + 4) * 480 + x + 4];
        TEST_ASSERT_NOT_EQUAL(dark, casing);
        // Each desk has its own monitor frame, keyboard and two separated legs.
        TEST_ASSERT_EQUAL_HEX16(casing, off[(y + 4) * 480 + x + 35]);
        TEST_ASSERT_NOT_EQUAL(off[(y + 22) * 480 + x + 20], off[(y + 27) * 480 + x + 20]);
        ++screens;
        if (on[(y + 4) * 480 + x + 20] != dark) {
          ++lit;
          TEST_ASSERT_EQUAL(side ? 0 : 2, place);
        }
      }
      TEST_ASSERT_EQUAL_HEX16(off[(y + 4) * 480 + bank + 41], off[(y + 30) * 480 + bank + 41]);
    }
  }
  TEST_ASSERT_EQUAL(24, screens);
  TEST_ASSERT_EQUAL(8, lit);
}

void test_bia_stands_at_the_second_to_last_row_and_all_eight_controls_are_reachable_on_foot() {
  using namespace harness;
  engine::GameState state;
  state.flags[static_cast<std::size_t>(gen::story::Flag::F_seen_aula_arrival)] = true;
  game::StoryRoom room(scenes, state, synth);
  TEST_ASSERT_TRUE(room.start_in("AULA", "from_hub"));
  scenes.start(&room);
  const auto* bia = room.find_actor("bia");
  TEST_ASSERT_NOT_NULL(bia);
  TEST_ASSERT_EQUAL(352, bia->x());
  TEST_ASSERT_EQUAL(240, bia->y());
  LGFX_Sprite band;
  band.setColorDepth(16);
  band.createSprite(480, 32);
  int visible = 0;
  for (int top = 0; top < 320; top += 32) {
    engine::Canvas canvas(band, top);
    canvas.fill(TFT_BLACK);
    bia->draw(canvas);
    for (int y = top; y < top + 32; ++y) {
      for (int x = 0; x < 480; ++x) {
        if (canvas.row(y)[x] == 0) continue;
        ++visible;
        TEST_ASSERT_TRUE(x >= 280 && x < 376);
        TEST_ASSERT_TRUE(y >= 16 && y < 248);
      }
    }
  }
  TEST_ASSERT_GREATER_THAN(100, visible);
  snapshot(room, "aula_multiple_desks_initial");

  for (int row = 3; row >= 0; --row) {
    const int y = 118 + row * 48;
    walk_to(room, 240, y);
    for (int side = 0; side < 2; ++side) {
      walk_to(room, side ? 266 : 214, y);
      room.player().face(side ? engine::Facing::Right : engine::Facing::Left);
      tick(platform::BTN_A);
      TEST_ASSERT_TRUE(room.script_running());
      TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, nullptr, 0));
      char flag_name[16];
      std::snprintf(flag_name, sizeof(flag_name), "aula_pc_%d%c", row + 1, side ? 'R' : 'L');
      TEST_ASSERT_TRUE(flag(state, flag_name) || (row == 0 && side == 1 && counter(state, "aula_errors") == 1));
      walk_to(room, 240, y);
    }
  }
  // The deliberately wrong complete route is checked only at the eighth PC.
  TEST_ASSERT_EQUAL(1, counter(state, "aula_errors"));
  TEST_ASSERT_EQUAL(0, flag(state, "memory_aula"));
  snapshot(room, "aula_multiple_desks_walked");
}

void test_unplugged_pcs_are_reachable_but_do_not_activate_an_adjacent_marked_pc() {
  using namespace harness;
  engine::GameState state;
  state.flags[static_cast<std::size_t>(gen::story::Flag::F_seen_aula_arrival)] = true;
  game::StoryRoom room(scenes, state, synth);
  TEST_ASSERT_TRUE(room.start_in("AULA", "from_hub"));
  scenes.start(&room);
  for (int row = 0; row < 4; ++row) {
    // Read the back row from in front so Bia's standing spot stays clear.
    const int y = row == 3 ? 238 : 142 + row * 48;
    walk_to(room, 240, y);
    for (int side = 0; side < 2; ++side) {
      for (int place = 0; place < 3; ++place) {
        if (place == (side ? 0 : 2)) continue;
        // Bia occupa il passaggio tra terza e quarta fila, a destra: quei banchi si leggono dall'altro lato.
        const bool behind_bia = row >= 2 && side == 1 && place >= 1;
        const int from = behind_bia ? (row == 2 ? 190 : 286) : y;
        if (behind_bia) walk_to(room, 240, from);
        walk_to(room, (side ? 288 : 64) + place * 44 + 20, from);
        room.player().face((row == 3) != behind_bia ? engine::Facing::Down : engine::Facing::Up);
        tick(platform::BTN_A);
        TEST_ASSERT_TRUE(room.script_running());
        TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, nullptr, 0));
        TEST_ASSERT_EQUAL(0, counter(state, "aula_step"));
        TEST_ASSERT_EQUAL(0, counter(state, "aula_errors"));
        TEST_ASSERT_EQUAL(0, flag(state, "memory_aula"));
        walk_to(room, 240, from);
        walk_to(room, 240, y);
      }
    }
  }
  for (int row = 1; row <= 4; ++row) {
    for (char side : {'L', 'R'}) {
      char name[16];
      std::snprintf(name, sizeof(name), "aula_pc_%d%c", row, side);
      TEST_ASSERT_EQUAL(0, flag(state, name));
    }
  }
}

void test_nothing_is_drawn_outside_the_room_walls() {
  for (bool powered : {false, true}) {
    game::AulaState state;
    state.pc_on.fill(powered);
    const auto frame = render(state);
    const auto dark = frame[0];
    for (int y = 0; y < 320; ++y) {
      for (int x = 0; x < 480; ++x) {
        if (x >= 29 && x < 451) continue;
        TEST_ASSERT_EQUAL_HEX16_MESSAGE(dark, frame[y * 480 + x], "fuori dalle pareti");
      }
    }
  }
}

void test_window_and_poster_hang_inside_the_back_wall() {
  const auto frame = render(game::AulaState{});
  const auto wall = frame[30 * 480 + 290];
  const auto trim = frame[55 * 480 + 100];
  // Stanno fra il bordo alto e il listello: niente sporge sul pavimento o nel buio.
  for (const auto& [left, right] : {std::pair{36, 68}, {300, 376}}) {
    int painted = 0;
    for (int y = 3; y < 54; ++y) {
      for (int x = left; x < right; ++x) painted += frame[y * 480 + x] != wall;
    }
    TEST_ASSERT_GREATER_THAN((right - left) * 40, painted);
    for (int x = left; x < right; ++x) TEST_ASSERT_EQUAL_HEX16(trim, frame[55 * 480 + x]);
  }
  for (int y = 3; y < 54; ++y) {
    TEST_ASSERT_EQUAL_HEX16(wall, frame[y * 480 + 34]);
    TEST_ASSERT_EQUAL_HEX16(wall, frame[y * 480 + 378]);
  }
}

void test_poster_is_read_from_the_floor_below_it() {
  using namespace harness;
  engine::GameState state;
  state.flags[static_cast<std::size_t>(gen::story::Flag::F_seen_aula_arrival)] = true;
  game::StoryRoom room(scenes, state, synth);
  TEST_ASSERT_TRUE(room.start_in("AULA", "from_hub"));
  scenes.start(&room);
  walk_to(room, 240, 72);
  walk_to(room, 338, 72);
  room.player().face(engine::Facing::Up);
  tick(platform::BTN_A);
  TEST_ASSERT_TRUE(room.script_running());
  snapshot(room, "aula_poster");
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, nullptr, 0));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_each_pc_changes_only_its_own_monitor_screen);
  RUN_TEST(test_rendering_is_pure_and_identical_across_band_sizes);
  RUN_TEST(test_floor_passage_reaches_the_back_door_and_central_aisle_is_clear);
  RUN_TEST(test_row_marks_match_across_the_aisle_and_have_distinct_silhouettes);
  RUN_TEST(test_hollow_and_filled_dots_remain_legible_with_all_monitors_on_or_off);
  RUN_TEST(test_three_separate_workstations_per_bank_keep_only_the_marked_pc_powered);
  RUN_TEST(test_bia_stands_at_the_second_to_last_row_and_all_eight_controls_are_reachable_on_foot);
  RUN_TEST(test_unplugged_pcs_are_reachable_but_do_not_activate_an_adjacent_marked_pc);
  RUN_TEST(test_nothing_is_drawn_outside_the_room_walls);
  RUN_TEST(test_window_and_poster_hang_inside_the_back_wall);
  RUN_TEST(test_poster_is_read_from_the_floor_below_it);
  return UNITY_END();
}
