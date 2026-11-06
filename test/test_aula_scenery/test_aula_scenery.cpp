#include <unity.h>

#include <cstdio>
#include <cstdlib>
#include <vector>

#include "game/aula_scenery.h"

namespace {

using Frame = std::vector<uint16_t>;

Frame render(const game::AulaState& state, int band_height = 32) {
  Frame frame(engine::Canvas::kWidth * engine::Canvas::kHeight);
  LGFX_Sprite band;
  band.setColorDepth(16);
  band.createSprite(engine::Canvas::kWidth, band_height);
  for (int top = 0; top < engine::Canvas::kHeight; top += band_height) {
    engine::Canvas canvas(band, top);
    game::draw_aula_background(canvas, state);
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

}  // namespace

void setUp() {}
void tearDown() {}

void test_each_pc_changes_only_its_own_monitor_screen() {
  const auto off = render(game::AulaState{});
  for (int i = 0; i < 8; ++i) {
    game::AulaState state;
    state.pc_on[i] = true;
    const auto on = render(state);
    int changed = 0;
    const int sx = (i % 2 ? 288 : 64) + 25;
    const int sy = 96 + (i / 2) * 48 + 3;
    for (int y = 0; y < 320; ++y) {
      for (int x = 0; x < 480; ++x) {
        if (off[y * 480 + x] == on[y * 480 + x]) continue;
        TEST_ASSERT_TRUE(x >= sx && x < sx + 52 && y >= sy && y < sy + 9);
        ++changed;
      }
    }
    TEST_ASSERT_EQUAL(52 * 9, changed);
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
    const int y = 99 + row * 48;
    for (int dy = 0; dy < 9; ++dy) {
      for (int dx = 0; dx < 9; ++dx) {
        const auto left = frame[(y + dy) * 480 + 149 + dx];
        const auto right = frame[(y + dy) * 480 + 373 + dx];
        TEST_ASSERT_EQUAL_HEX16(left, right);
        shapes[row].push_back(left);
      }
    }
    // Every silhouette reaches all nine rows and its full width.
    const auto ink = frame[(y + 4) * 480 + 153];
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
      const int y = 99 + row * 48;
      const int hollow_x = row < 2 ? 165 : 389;
      const int filled_x = row < 2 ? 389 : 165;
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

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_each_pc_changes_only_its_own_monitor_screen);
  RUN_TEST(test_rendering_is_pure_and_identical_across_band_sizes);
  RUN_TEST(test_floor_passage_reaches_the_back_door_and_central_aisle_is_clear);
  RUN_TEST(test_row_marks_match_across_the_aisle_and_have_distinct_silhouettes);
  RUN_TEST(test_hollow_and_filled_dots_remain_legible_with_all_monitors_on_or_off);
  return UNITY_END();
}
