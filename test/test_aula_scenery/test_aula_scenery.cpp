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

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_each_pc_changes_only_its_own_monitor_screen);
  RUN_TEST(test_rendering_is_pure_and_identical_across_band_sizes);
  RUN_TEST(test_floor_passage_reaches_the_back_door_and_central_aisle_is_clear);
  return UNITY_END();
}
