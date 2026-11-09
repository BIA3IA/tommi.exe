#include <unity.h>

#include <cstdio>
#include <cstdlib>
#include <vector>

#include "game/hub_scenery.h"
#include "engine/image.h"

namespace {

using Frame = std::vector<uint16_t>;

Frame render(bool one, bool two, bool three, bool aula, int height = 32) {
  Frame result(engine::Canvas::kWidth * engine::Canvas::kHeight);
  LGFX_Sprite band;
  band.setColorDepth(16);
  band.createSprite(engine::Canvas::kWidth, height);
  for (int top = 0; top < engine::Canvas::kHeight; top += height) {
    engine::Canvas canvas(band, top);
    canvas.fill(TFT_BLACK);
    game::draw_hub_background(canvas, one, two, three, aula);
    game::draw_hub_objects(canvas, 0, 321);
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
  const auto initial = render(false, false, false, false);
  const int seal_x[] = {194, 194, 268, 268};
  const int seal_y[] = {3, 29, 3, 29};
  for (int i = 0; i < 4; ++i) {
    const auto single = render(i == 0, i == 1, i == 3, i == 2);
    for (int j = 0; j < 4; ++j) {
      TEST_ASSERT_EQUAL(i == j, changed(initial, single, seal_x[j], seal_y[j], 20, 22));
    }
  }
}

void test_passages_follow_the_required_memory_and_main_door_needs_all_four() {
  const auto initial = render(false, false, false, false);
  const auto one = render(true, false, false, false);
  const auto two = render(false, true, false, false);
  const auto three = render(false, false, true, false);
  TEST_ASSERT_TRUE(changed(initial, one, 448, 160, 32, 64));
  TEST_ASSERT_FALSE(changed(initial, two, 448, 160, 32, 64));
  TEST_ASSERT_FALSE(changed(initial, three, 448, 160, 32, 64));
  TEST_ASSERT_FALSE(changed(initial, two, 224, 288, 32, 32));
  const auto aula = render(false, false, false, true);
  TEST_ASSERT_TRUE(changed(initial, aula, 224, 288, 32, 32));
  TEST_ASSERT_TRUE(changed(initial, two, 160, 0, 32, 64));
  TEST_ASSERT_FALSE(changed(initial, aula, 160, 0, 32, 64));
  TEST_ASSERT_FALSE(changed(initial, one, 224, 288, 32, 32));
  TEST_ASSERT_FALSE(changed(initial, three, 224, 288, 32, 32));
  const auto all = render(true, true, true, true);
  TEST_ASSERT_TRUE(changed(initial, all, 216, 0, 48, 80));
  // La cornice alta resta identica al cambiare dei sigilli.
  for (const auto* frame : {&initial, &one, &two, &three, &all}) {
    TEST_ASSERT_EQUAL_HEX16(initial[35 * 480 + 218], (*frame)[35 * 480 + 218]);
  }
  snapshot(initial, "hub_scenery_initial");
  snapshot(all, "hub_scenery_complete");
}

void test_unlocked_passages_are_continuous_floor_without_a_door_leaf() {
  const auto open = render(true, true, true, true);
  const auto locked = render(false, false, false, false);
  TEST_ASSERT_EQUAL_HEX16(open[200 * 480 + 16], open[200 * 480 + 466]);
  TEST_ASSERT_EQUAL_HEX16(open[250 * 480 + 240], open[302 * 480 + 240]);
  TEST_ASSERT_TRUE(changed(locked, open, 454, 164, 5, 56));
  TEST_ASSERT_TRUE(changed(locked, open, 228, 296, 24, 5));
}

void test_aula_is_a_recessed_classroom_door_lit_only_after_memory_2() {
  const auto locked = render(false, false, false, false);
  const auto open = render(false, true, false, false);
  const uint16_t floor = locked[250 * 480 + 240];
  // L'anta resta un'anta anche da sbloccata: non è più un varco di pavimento.
  for (const auto* frame : {&locked, &open}) {
    TEST_ASSERT_NOT_EQUAL(floor, (*frame)[48 * 480 + 176]);
    TEST_ASSERT_EQUAL_HEX16(locked[6 * 480 + 176], (*frame)[6 * 480 + 176]);
  }
  TEST_ASSERT_TRUE(changed(locked, open, 164, 45, 24, 5));
  TEST_ASSERT_TRUE(changed(locked, open, 170, 23, 4, 12));
  TEST_ASSERT_FALSE(changed(locked, open, 160, 0, 32, 20));
}

void test_memory_changes_leave_the_rest_of_the_room_untouched() {
  const auto initial = render(false, false, false, false);
  for (int mask = 1; mask < 16; ++mask) {
    const auto later = render(mask & 1, mask & 2, mask & 4, mask & 8);
    for (int y = 0; y < 320; ++y) {
      for (int x = 0; x < 480; ++x) {
        if (inside(x, y, 194, 3, 20, 48) || inside(x, y, 268, 3, 20, 48) ||
            inside(x, y, 216, 0, 48, 80) || inside(x, y, 160, 0, 32, 64) ||
            inside(x, y, 448, 160, 32, 64) || inside(x, y, 224, 288, 32, 32)) continue;
        TEST_ASSERT_EQUAL_HEX16(initial[y * 480 + x], later[y * 480 + x]);
      }
    }
  }
}

void test_counter_counts_all_four_flags_and_final_threshold_requires_every_seal() {
  const auto initial = render(false, false, false, false);
  Frame counts[5];
  for (int mask = 0; mask < 16; ++mask) {
    const auto frame = render(mask & 1, mask & 2, mask & 4, mask & 8);
    int count = 0;
    for (int i = 0; i < 4; ++i) count += (mask >> i) & 1;
    if (counts[count].empty()) counts[count] = frame;
    TEST_ASSERT_FALSE(changed(counts[count], frame, 231, 38, 18, 8));
    TEST_ASSERT_EQUAL(mask == 15, changed(initial, frame, 222, 61, 36, 4));
  }
  for (int count = 1; count < 5; ++count) {
    TEST_ASSERT_TRUE(changed(counts[count - 1], counts[count], 231, 38, 18, 8));
  }
}

void test_drawing_is_pure_and_identical_across_band_sizes() {
  for (int mask = 0; mask < 16; ++mask) {
    const auto frame = render(mask & 1, mask & 2, mask & 4, mask & 8, 320);
    TEST_ASSERT_TRUE(frame == render(mask & 1, mask & 2, mask & 4, mask & 8, 32));
    TEST_ASSERT_TRUE(frame == render(mask & 1, mask & 2, mask & 4, mask & 8, 64));
    TEST_ASSERT_TRUE(frame == render(mask & 1, mask & 2, mask & 4, mask & 8, 320));
  }
}


void test_east_wall_is_continuous_where_the_window_was_removed() {
  const auto frame = render(false, false, false, false);
  for (int y = 96; y < 128; ++y) {
    for (int x = 448; x < 480; ++x) {
      TEST_ASSERT_EQUAL_HEX16(frame[80 * 480 + x], frame[y * 480 + x]);
    }
  }
}

void test_four_gpu_cards_are_separately_visible_near_the_computer() {
  const auto frame = render(false, false, false, false);
  const auto& image = gen::img::images_hub_gpus;
  struct Card { int x, y, sx, sy; };
  for (const auto& card : {Card{384, 104, 0, 0}, {412, 116, 32, 0},
                            {372, 138, 0, 16}, {412, 144, 32, 16}}) {
    int visible = 0;
    for (int y = 0; y < 16; ++y) {
      for (int x = 0; x < 32; ++x) {
        const auto index = image.pixels[(card.sy + y) * image.width + card.sx + x];
        if (!index) continue;
        ++visible;
        TEST_ASSERT_EQUAL_HEX16(image.palette[index], frame[(card.y + y) * 480 + card.x + x]);
      }
    }
    TEST_ASSERT_GREATER_THAN(100, visible);
  }
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_each_seal_reflects_its_own_flag);
  RUN_TEST(test_passages_follow_the_required_memory_and_main_door_needs_all_four);
  RUN_TEST(test_unlocked_passages_are_continuous_floor_without_a_door_leaf);
  RUN_TEST(test_aula_is_a_recessed_classroom_door_lit_only_after_memory_2);
  RUN_TEST(test_memory_changes_leave_the_rest_of_the_room_untouched);
  RUN_TEST(test_counter_counts_all_four_flags_and_final_threshold_requires_every_seal);
  RUN_TEST(test_drawing_is_pure_and_identical_across_band_sizes);
  RUN_TEST(test_east_wall_is_continuous_where_the_window_was_removed);
  RUN_TEST(test_four_gpu_cards_are_separately_visible_near_the_computer);
  return UNITY_END();
}
