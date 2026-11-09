#include <unity.h>

#include <cstdio>
#include <cstdlib>
#include <vector>

#include "game/station_effects.h"

namespace {

using Frame = std::vector<uint16_t>;

Frame render(const game::StationEffects& effects, int band_height = 32, bool background = true) {
  Frame frame(engine::Canvas::kWidth * engine::Canvas::kHeight);
  LGFX_Sprite band;
  band.setColorDepth(16);
  band.createSprite(engine::Canvas::kWidth, band_height);
  for (int top = 0; top < engine::Canvas::kHeight; top += band_height) {
    engine::Canvas canvas(band, top);
    canvas.fill(TFT_BLACK);
    if (background) {
      effects.draw_background(canvas);
      effects.draw_objects(canvas, 0, 321);
    }
    effects.draw_foreground(canvas);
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

void update(game::StationEffects& effects, int ticks) {
  for (int i = 0; i < ticks; ++i) effects.update();
}

int visible(const Frame& frame) {
  int count = 0;
  for (uint16_t pixel : frame) count += pixel != 0;
  return count;
}

}  // namespace

void setUp() {}
void tearDown() {}

void test_rain_moves_and_drawing_does_not_advance_it() {
  game::StationEffects effects;
  effects.reset(false);
  const auto first = render(effects, 32, false);
  TEST_ASSERT_GREATER_THAN(0, visible(first));
  TEST_ASSERT_TRUE(first == render(effects, 32, false));
  effects.update();
  TEST_ASSERT_TRUE(first != render(effects, 32, false));
  snapshot(render(effects), "station_effects_rain");
}

void test_solving_clears_rain_gradually_and_reentry_is_dry() {
  game::StationEffects effects;
  effects.reset(false);
  const int initial = visible(render(effects, 32, false));
  effects.solve();
  update(effects, 45);
  const int clearing = visible(render(effects, 32, false));
  TEST_ASSERT_GREATER_THAN(0, clearing);
  TEST_ASSERT_LESS_THAN(initial, clearing);
  update(effects, 45);
  TEST_ASSERT_EQUAL(0, visible(render(effects, 32, false)));
  effects.reset(true);
  TEST_ASSERT_EQUAL(0, visible(render(effects, 32, false)));
  snapshot(render(effects), "station_effects_dry");
}

void test_only_middle_clock_starts_after_solving() {
  game::StationEffects effects;
  effects.reset(true);
  const auto first = render(effects);
  update(effects, 30);
  const auto later = render(effects);
  bool middle_changed = false;
  for (int y = 64; y < 96; ++y) {
    for (int x = 96; x < 128; ++x) TEST_ASSERT_EQUAL_HEX16(first[y * 480 + x], later[y * 480 + x]);
    for (int x = 224; x < 256; ++x) middle_changed |= first[y * 480 + x] != later[y * 480 + x];
    for (int x = 352; x < 384; ++x) TEST_ASSERT_EQUAL_HEX16(first[y * 480 + x], later[y * 480 + x]);
  }
  TEST_ASSERT_TRUE(middle_changed);
}

void test_train_arrives_opens_and_holds_without_restarting() {
  game::StationEffects effects;
  effects.reset(true);
  const auto empty = render(effects);
  TEST_ASSERT_FALSE(effects.train_ready());
  effects.start_train();
  update(effects, 36);
  TEST_ASSERT_FALSE(effects.train_ready());
  TEST_ASSERT_TRUE(empty != render(effects));
  snapshot(render(effects), "station_effects_train_arriving");
  update(effects, 36);
  const auto closed = render(effects);
  snapshot(closed, "station_effects_train_closed");
  TEST_ASSERT_FALSE(effects.train_ready());
  update(effects, 18);
  const auto opened = render(effects);
  TEST_ASSERT_TRUE(effects.train_ready());
  TEST_ASSERT_NOT_EQUAL(closed[17 * 480 + 239], opened[17 * 480 + 239]);
  effects.start_train();
  TEST_ASSERT_TRUE(effects.train_ready());
  update(effects, 20);
  // The train stays still; the running clock may continue changing.
  const auto held = render(effects);
  for (int i = 0; i < 480 * 32; ++i) TEST_ASSERT_EQUAL_HEX16(opened[i], held[i]);
  snapshot(opened, "station_effects_train");
  effects.reset(true);
  TEST_ASSERT_FALSE(effects.train_ready());
  const auto reset = render(effects);
  for (int i = 0; i < 480 * 32; ++i) TEST_ASSERT_EQUAL_HEX16(empty[i], reset[i]);
}

void test_kuromi_waits_on_the_table_only_while_flagged() {
  game::StationEffects effects;
  effects.reset(true);
  const auto empty = render(effects);
  effects.set_kuromi_waiting(true);
  const auto waiting = render(effects);
  int changed = 0;
  for (int y = 0; y < 320; ++y) {
    for (int x = 0; x < 480; ++x) {
      if (empty[y * 480 + x] == waiting[y * 480 + x]) continue;
      ++changed;
      // Solo sul piano del tavolino: niente sbavature sul resto della scena.
      TEST_ASSERT_TRUE(x >= 224 && x < 256 && y >= 224 && y < 256);
    }
  }
  TEST_ASSERT_GREATER_THAN(40, changed);
  snapshot(waiting, "station_kuromi_waiting");
  effects.set_kuromi_waiting(false);
  TEST_ASSERT_TRUE(empty == render(effects));
}

void test_rendering_is_identical_across_band_sizes() {
  game::StationEffects effects;
  effects.reset(false);
  effects.start_train();
  update(effects, 38);
  const auto reference = render(effects, 320);
  TEST_ASSERT_TRUE(reference == render(effects, 32));
  TEST_ASSERT_TRUE(reference == render(effects, 64));
  TEST_ASSERT_TRUE(reference == render(effects, 320));
}

bool clock_changed(const Frame& a, const Frame& b, int x0) {
  for (int y = 64; y < 96; ++y) {
    for (int x = x0; x < x0 + 32; ++x) {
      if (a[y * 480 + x] != b[y * 480 + x]) return true;
    }
  }
  return false;
}

void test_hands_follow_the_clock_state_one_clock_at_a_time() {
  game::StationEffects effects;
  effects.reset(false);
  const auto start = render(effects);
  snapshot(start, "station_effects_clocks_start");
  effects.set_clocks(4, 0, 0);
  const auto left = render(effects, 32);
  TEST_ASSERT_TRUE(clock_changed(start, left, 96));
  TEST_ASSERT_FALSE(clock_changed(start, left, 224));
  TEST_ASSERT_FALSE(clock_changed(start, left, 352));
  effects.set_clocks(5, 0, 4);
  const auto solved = render(effects, 32);
  TEST_ASSERT_TRUE(clock_changed(left, solved, 352));
  TEST_ASSERT_FALSE(clock_changed(left, solved, 224));
  TEST_ASSERT_TRUE(solved == render(effects, 64));
  snapshot(solved, "station_effects_clocks_agreed");
  // Un giro completo torna al punto di partenza.
  effects.set_clocks(12, 12, 12);
  TEST_ASSERT_TRUE(start == render(effects));
  TEST_ASSERT_EQUAL(2, game::StationEffects::clock_hour(0, 5));
  TEST_ASSERT_EQUAL(5, game::StationEffects::clock_hour(1, 0));
  TEST_ASSERT_EQUAL(8, game::StationEffects::clock_hour(2, 4));
}

constexpr uint16_t swapped(uint16_t color) { return static_cast<uint16_t>((color >> 8) | (color << 8)); }

// I pixel di `color` attorno al centro del riflesso, per quadrante: 0 su-sinistra, 1 su-destra,
// 2 giù-sinistra, 3 giù-destra. La riga e la colonna del perno non contano.
std::vector<int> quadrants(const Frame& frame, uint16_t color) {
  const int cx = game::StationEffects::kPuddleX, cy = game::StationEffects::kPuddleY;
  std::vector<int> out(4);
  for (int y = cy - 10; y <= cy + 10; ++y) {
    for (int x = cx - 10; x <= cx + 11; ++x) {
      if (frame[y * 480 + x] != swapped(color)) continue;
      if (y >= cy && y <= cy + 1) continue;
      if (x >= cx && x <= cx + 1) continue;
      out[(y > cy ? 2 : 0) + (x > cx ? 1 : 0)]++;
    }
  }
  return out;
}

// L'indizio da guardare: sotto l'orologio di destra la pozzanghera mostra un quadrante capovolto
// (lancetta corta su-sinistra, minuti giù-destra, gancio in basso) che non segue le lancette vere.
void test_the_puddle_shows_the_right_clock_upside_down() {
  constexpr uint16_t kHand = 0x1907;  // rgb(24, 32, 56)
  constexpr uint16_t kFace = 0x530F;  // rgb(84, 98, 126)
  game::StationEffects effects;
  effects.reset(true);
  const auto dry = render(effects);
  const auto hands = quadrants(dry, kHand);
  TEST_ASSERT_GREATER_THAN(1, hands[0]);
  TEST_ASSERT_EQUAL(0, hands[1]);
  TEST_ASSERT_EQUAL(0, hands[2]);
  TEST_ASSERT_GREATER_THAN(1, hands[3]);
  int face = 0;
  for (int count : quadrants(dry, kFace)) face += count;
  TEST_ASSERT_GREATER_THAN(100, face);
  // Il gancio sta sotto il quadrante, come in un riflesso vero.
  const int cx = game::StationEffects::kPuddleX, cy = game::StationEffects::kPuddleY;
  TEST_ASSERT_NOT_EQUAL(dry[(cy + 12) * 480 + cx], dry[(cy - 12) * 480 + cx]);
  snapshot(dry, "station_effects_clock_puddle");

  // Non è uno specchio dello stato: girare gli orologi non lo cambia, e c'è anche sotto la pioggia.
  for (int steps = 0; steps < 12; ++steps) {
    effects.set_clocks(steps, steps, steps);
    const auto turned = render(effects);
    for (int y = cy - 12; y <= cy + 16; ++y) {
      for (int x = cx - 20; x <= cx + 20; ++x) TEST_ASSERT_EQUAL_HEX16(dry[y * 480 + x], turned[y * 480 + x]);
    }
  }
  game::StationEffects raining;
  raining.reset(false);
  int wet_face = 0;
  for (int count : quadrants(render(raining), kFace)) wet_face += count;
  TEST_ASSERT_GREATER_THAN(80, wet_face);
}

void test_only_the_middle_clock_has_the_blue_diamond() {
  game::StationEffects effects;
  effects.reset(false);
  const auto frame = render(effects);
  auto blue = [&](int x0) {
    int count = 0;
    for (int y = 64; y < 96; ++y) {
      for (int x = x0; x < x0 + 32; ++x) count += frame[y * 480 + x] == 0x7F2B;  // il canvas tiene i pixel con i byte scambiati
    }
    return count;
  };
  TEST_ASSERT_GREATER_THAN(0, blue(224));
  TEST_ASSERT_EQUAL(0, blue(96));
  TEST_ASSERT_EQUAL(0, blue(352));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_rain_moves_and_drawing_does_not_advance_it);
  RUN_TEST(test_solving_clears_rain_gradually_and_reentry_is_dry);
  RUN_TEST(test_only_middle_clock_starts_after_solving);
  RUN_TEST(test_train_arrives_opens_and_holds_without_restarting);
  RUN_TEST(test_kuromi_waits_on_the_table_only_while_flagged);
  RUN_TEST(test_rendering_is_identical_across_band_sizes);
  RUN_TEST(test_hands_follow_the_clock_state_one_clock_at_a_time);
  RUN_TEST(test_only_the_middle_clock_has_the_blue_diamond);
  RUN_TEST(test_the_puddle_shows_the_right_clock_upside_down);
  return UNITY_END();
}
