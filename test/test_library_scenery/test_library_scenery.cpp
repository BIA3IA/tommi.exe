#include <unity.h>

#include <cstdio>
#include <cstdlib>
#include <vector>

#include "game/library_scenery.h"

namespace {

using Frame = std::vector<uint16_t>;

Frame render(bool solved, int band_height = 32) {
  Frame frame(engine::Canvas::kWidth * engine::Canvas::kHeight);
  LGFX_Sprite band;
  band.setColorDepth(16);
  band.createSprite(engine::Canvas::kWidth, band_height);
  for (int top = 0; top < engine::Canvas::kHeight; top += band_height) {
    engine::Canvas canvas(band, top);
    game::draw_library_background(canvas, solved);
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

void test_memory_opens_the_ledger_without_changing_other_objects() {
  const auto locked = render(false);
  const auto opened = render(true);
  int changed = 0;
  for (int y = 0; y < engine::Canvas::kHeight; ++y) {
    for (int x = 0; x < engine::Canvas::kWidth; ++x) {
      if (locked[y * 480 + x] == opened[y * 480 + x]) continue;
      TEST_ASSERT_TRUE(x >= 224 && x < 256 && y >= 64 && y < 96);
      ++changed;
    }
  }
  TEST_ASSERT_GREATER_THAN(100, changed);
  TEST_ASSERT_NOT_EQUAL(locked[70 * 480 + 233], opened[70 * 480 + 233]);
  snapshot(locked, "library_scenery_locked");
  snapshot(opened, "library_scenery_open");
}

void test_rendering_is_pure_and_identical_across_band_sizes() {
  for (bool solved : {false, true}) {
    const auto reference = render(solved, 320);
    TEST_ASSERT_TRUE(reference == render(solved, 32));
    TEST_ASSERT_TRUE(reference == render(solved, 64));
    TEST_ASSERT_TRUE(reference == render(solved, 320));
  }
}

void test_east_passage_stays_visibly_separate_from_wall_furniture() {
  const auto frame = render(false);
  // Clear central doorway, the lower wood catalogue, and the northern wall are distinct.
  TEST_ASSERT_NOT_EQUAL(frame[190 * 480 + 460], frame[238 * 480 + 460]);
  TEST_ASSERT_NOT_EQUAL(frame[190 * 480 + 460], frame[85 * 480 + 452]);
  TEST_ASSERT_EQUAL_HEX16(frame[190 * 480 + 459], frame[190 * 480 + 470]);
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_memory_opens_the_ledger_without_changing_other_objects);
  RUN_TEST(test_rendering_is_pure_and_identical_across_band_sizes);
  RUN_TEST(test_east_passage_stays_visibly_separate_from_wall_furniture);
  return UNITY_END();
}
