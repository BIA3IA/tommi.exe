#include <unity.h>

#include <cstdio>
#include <cstdlib>
#include <vector>

#include "game/hub_scenery.h"

namespace {

using Frame = std::vector<uint16_t>;

Frame render(bool one, bool two, bool three, int height = 32) {
  Frame result(engine::Canvas::kWidth * engine::Canvas::kHeight);
  LGFX_Sprite band;
  band.setColorDepth(16);
  band.createSprite(engine::Canvas::kWidth, height);
  for (int top = 0; top < engine::Canvas::kHeight; top += height) {
    engine::Canvas canvas(band, top);
    canvas.fill(TFT_BLACK);
    game::draw_hub_background(canvas, one, two, three);
    for (int y = top; y < top + height; ++y) {
      for (int x = 0; x < engine::Canvas::kWidth; ++x) result[y * engine::Canvas::kWidth + x] = canvas.row(y)[x];
    }
  }
  return result;
}

bool changed(const Frame& a, const Frame& b, int x, int y, int w, int h) {
  for (int py = y; py < y + h; ++py) {
    for (int px = x; px < x + w; ++px) if (a[py * 480 + px] != b[py * 480 + px]) return true;
  }
  return false;
}

bool inside(int x, int y, int rx, int ry, int w, int h) {
  return x >= rx && x < rx + w && y >= ry && y < ry + h;
}

void snapshot(const Frame& frame, const char* name) {
  const char* dir = std::getenv("TOMMI_FRAMES");
  if (!dir) return;
  char path[256];
  std::snprintf(path, sizeof(path), "%s/%s.ppm", dir, name);
  FILE* file = std::fopen(path, "wb");
  TEST_ASSERT_NOT_NULL(file);
  std::fprintf(file, "P6\n480 320\n255\n");
  for (uint16_t pixel : frame) {
    const uint16_t rgb565 = (pixel >> 8) | (pixel << 8);
    const unsigned char rgb[] = {static_cast<unsigned char>((rgb565 >> 11) << 3),
                                 static_cast<unsigned char>(((rgb565 >> 5) & 63) << 2),
                                 static_cast<unsigned char>((rgb565 & 31) << 3)};
    std::fwrite(rgb, 1, 3, file);
  }
  std::fclose(file);
}

}  // namespace

void setUp() {}
void tearDown() {}

void test_each_seal_reflects_its_own_flag() {
  const auto initial = render(false, false, false);
  const int seal_x[] = {202, 230, 258};
  for (int i = 0; i < 3; ++i) {
    const auto single = render(i == 0, i == 1, i == 2);
    for (int j = 0; j < 3; ++j) {
      TEST_ASSERT_EQUAL(i == j, changed(initial, single, seal_x[j], 7, 20, 22));
    }
  }
}

void test_passages_follow_the_required_memory_and_main_door_needs_all_three() {
  const auto initial = render(false, false, false);
  const auto one = render(true, false, false);
  const auto two = render(false, true, false);
  const auto three = render(false, false, true);
  TEST_ASSERT_TRUE(changed(initial, one, 448, 160, 32, 64));
  TEST_ASSERT_FALSE(changed(initial, two, 448, 160, 32, 64));
  TEST_ASSERT_FALSE(changed(initial, three, 448, 160, 32, 64));
  TEST_ASSERT_TRUE(changed(initial, two, 224, 288, 32, 32));
  TEST_ASSERT_FALSE(changed(initial, one, 224, 288, 32, 32));
  TEST_ASSERT_FALSE(changed(initial, three, 224, 288, 32, 32));
  const auto all = render(true, true, true);
  TEST_ASSERT_TRUE(changed(initial, all, 224, 32, 32, 32));
  // The common closed-door frame stays in place; only the latch/threshold signal changes.
  for (const auto* frame : {&initial, &one, &two, &three, &all}) {
    TEST_ASSERT_EQUAL_HEX16(initial[35 * 480 + 227], (*frame)[35 * 480 + 227]);
  }
  snapshot(initial, "hub_scenery_initial");
  snapshot(all, "hub_scenery_complete");
}

void test_memory_changes_leave_the_rest_of_the_room_untouched() {
  const auto initial = render(false, false, false);
  for (int mask = 1; mask < 8; ++mask) {
    const auto later = render(mask & 1, mask & 2, mask & 4);
    for (int y = 0; y < 320; ++y) {
      for (int x = 0; x < 480; ++x) {
        if (inside(x, y, 202, 7, 76, 22) || inside(x, y, 224, 32, 32, 32) ||
            inside(x, y, 448, 160, 32, 64) || inside(x, y, 224, 288, 32, 32) ||
            inside(x, y, 327, 38, 17, 2)) continue;
        TEST_ASSERT_EQUAL_HEX16(initial[y * 480 + x], later[y * 480 + x]);
      }
    }
  }
}

void test_drawing_is_pure_and_identical_across_band_sizes() {
  for (int mask = 0; mask < 8; ++mask) {
    const auto frame = render(mask & 1, mask & 2, mask & 4, 320);
    TEST_ASSERT_TRUE(frame == render(mask & 1, mask & 2, mask & 4, 32));
    TEST_ASSERT_TRUE(frame == render(mask & 1, mask & 2, mask & 4, 64));
    TEST_ASSERT_TRUE(frame == render(mask & 1, mask & 2, mask & 4, 320));
  }
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_each_seal_reflects_its_own_flag);
  RUN_TEST(test_passages_follow_the_required_memory_and_main_door_needs_all_three);
  RUN_TEST(test_memory_changes_leave_the_rest_of_the_room_untouched);
  RUN_TEST(test_drawing_is_pure_and_identical_across_band_sizes);
  return UNITY_END();
}
