#include <unity.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <utility>
#include <vector>

#include "game/observer_effects.h"
#include "generated/story.h"

namespace {

using Pixels = std::vector<uint16_t>;

Pixels render(const game::ObserverEffects& effects, int band_height = 32) {
  Pixels pixels(engine::Canvas::kWidth * engine::Canvas::kHeight);
  LGFX_Sprite band;
  band.setColorDepth(16);
  band.createSprite(engine::Canvas::kWidth, band_height);
  for (int top = 0; top < engine::Canvas::kHeight; top += band_height) {
    engine::Canvas canvas(band, top);
    canvas.fill(0);
    effects.draw_background(canvas);
    std::memcpy(pixels.data() + top * engine::Canvas::kWidth, band.getBuffer(),
                engine::Canvas::kWidth * band_height * sizeof(uint16_t));
  }
  return pixels;
}

uint16_t swapped(uint16_t color) { return static_cast<uint16_t>((color >> 8) | (color << 8)); }

int eye_pixels(const Pixels& pixels) {
  int count = 0;
  for (int y = 26; y < 74; ++y) {
    for (int x = 164; x < 316; ++x) {
      const uint16_t p = pixels[y * engine::Canvas::kWidth + x];
      count += p == swapped(0xB6F1) || p == swapped(0x73E3) || p == swapped(0xFFFC);
    }
  }
  return count;
}

bool region_differs(const Pixels& a, const Pixels& b, int x, int y, int w, int h) {
  for (int yy = y; yy < y + h; ++yy) {
    for (int xx = x; xx < x + w; ++xx) {
      const int index = yy * engine::Canvas::kWidth + xx;
      if (a[index] != b[index]) return true;
    }
  }
  return false;
}

void snapshot(const Pixels& pixels, const char* name) {
  const char* dir = std::getenv("TOMMI_FRAMES");
  if (!dir) return;
  char path[256];
  std::snprintf(path, sizeof(path), "%s/%s.ppm", dir, name);
  FILE* f = std::fopen(path, "wb");
  TEST_ASSERT_NOT_NULL(f);
  std::fprintf(f, "P6\n480 320\n255\n");
  for (uint16_t stored : pixels) {
    const uint16_t p = swapped(stored);
    const unsigned char rgb[] = {static_cast<unsigned char>((p >> 11) << 3),
                                 static_cast<unsigned char>(((p >> 5) & 63) << 2),
                                 static_cast<unsigned char>((p & 31) << 3)};
    std::fwrite(rgb, 1, 3, f);
  }
  std::fclose(f);
}

}  // namespace

void setUp() {}
void tearDown() {}

void test_reveal_narrows_the_eye_and_reentry_keeps_it_narrow() {
  game::ObserverEffects effects;
  effects.reset(false, false);
  const Pixels open = render(effects);
  TEST_ASSERT_GREATER_THAN(1000, eye_pixels(open));
  snapshot(open, "observer_effects_open");
  effects.reveal();
  for (int i = 0; i < 24; ++i) effects.update();
  const Pixels narrow = render(effects);
  TEST_ASSERT_GREATER_THAN(0, eye_pixels(narrow));
  TEST_ASSERT_LESS_THAN(eye_pixels(open), eye_pixels(narrow));
  TEST_ASSERT_TRUE(region_differs(open, narrow, 256, 90, 36, 38));
  TEST_ASSERT_FALSE(effects.eye_closed());
  snapshot(narrow, "observer_effects_reveal");

  game::ObserverEffects reentered;
  reentered.reset(true, false);
  TEST_ASSERT_EQUAL(eye_pixels(narrow), eye_pixels(render(reentered)));
}

void test_eye_closes_over_time_and_stays_closed_after_reentry() {
  game::ObserverEffects effects;
  effects.reset(true, false);
  const Pixels before = render(effects);
  effects.close_eye();
  for (int i = 0; i < 30; ++i) effects.update();
  TEST_ASSERT_FALSE(effects.eye_closed());
  const Pixels middle = render(effects);
  TEST_ASSERT_LESS_THAN(eye_pixels(before), eye_pixels(middle));
  for (int i = 0; i < 30; ++i) effects.update();
  TEST_ASSERT_TRUE(effects.eye_closed());
  const Pixels closed = render(effects);
  TEST_ASSERT_TRUE(region_differs(before, closed, 164, 26, 152, 48));
  TEST_ASSERT_LESS_THAN(eye_pixels(middle), eye_pixels(closed));
  snapshot(closed, "observer_effects_closed");
  game::ObserverEffects reentered;
  reentered.reset(true, true);
  TEST_ASSERT_TRUE(reentered.eye_closed());
  TEST_ASSERT_EQUAL(eye_pixels(closed), eye_pixels(render(reentered)));
}

void test_static_moves_but_repeated_draw_does_not_advance_animation() {
  game::ObserverEffects effects;
  effects.reset(false, false);
  const Pixels before = render(effects);
  const Pixels same = render(effects);
  TEST_ASSERT_EQUAL_UINT16_ARRAY(before.data(), same.data(), before.size());
  for (int i = 0; i < 8; ++i) effects.update();
  const Pixels after = render(effects);
  TEST_ASSERT_TRUE(region_differs(before, after, 32, 34, 92, 30));
  TEST_ASSERT_FALSE(region_differs(before, after, 164, 26, 152, 48));
}

void test_all_states_render_identically_in_full_frame_and_bands() {
  game::ObserverEffects effects;
  for (int state = 0; state < 3; ++state) {
    for (int tick : {0, 24, 151, 153, 158}) {
      effects.reset(state > 0, state == 2);
      for (int i = 0; i < tick; ++i) effects.update();
      const Pixels full = render(effects, 320);
      for (int band_height : {32, 64}) {
        const Pixels bands = render(effects, band_height);
        TEST_ASSERT_EQUAL_UINT16_ARRAY(full.data(), bands.data(), full.size());
      }
    }
  }
}

void test_eye_has_balanced_proportions_and_a_complete_blink() {
  game::ObserverEffects effects;
  effects.reset(false, false);
  const Pixels open = render(effects);
  int min_x = 480, min_y = 320, max_x = 0, max_y = 0;
  for (int y = 16; y < 80; ++y) {
    for (int x = 164; x < 316; ++x) {
      const uint16_t pixel = open[y * 480 + x];
      if (pixel != swapped(0xB6F1) && pixel != swapped(0x73E3) && pixel != swapped(0xFFFC)) continue;
      if (x < min_x) min_x = x;
      if (x > max_x) max_x = x;
      if (y < min_y) min_y = y;
      if (y > max_y) max_y = y;
    }
  }
  TEST_ASSERT_GREATER_THAN(30, max_y - min_y + 1);
  TEST_ASSERT_LESS_OR_EQUAL((max_y - min_y + 1) * 5 / 2, max_x - min_x + 1);
  for (int i = 0; i < 80; ++i) effects.update();
  const Pixels looking = render(effects);
  for (int i = 80; i < 153; ++i) effects.update();
  TEST_ASSERT_LESS_THAN(eye_pixels(open), eye_pixels(render(effects)));
  TEST_ASSERT_FALSE(effects.eye_closed());
  for (int i = 153; i < 158; ++i) effects.update();
  TEST_ASSERT_EQUAL(eye_pixels(looking), eye_pixels(render(effects)));
}

void solve(engine::GameState& state) {
  using gen::story::Counter;
  const std::pair<Counter, int> turns[] = {
      {Counter::C_pipe_0_1, 2}, {Counter::C_pipe_0_2, 1}, {Counter::C_pipe_0_3, 1}, {Counter::C_pipe_1_0, 3},
      {Counter::C_pipe_1_1, 2}, {Counter::C_pipe_1_2, 2}, {Counter::C_pipe_1_3, 1}, {Counter::C_pipe_2_0, 3},
      {Counter::C_pipe_2_1, 3}, {Counter::C_pipe_2_2, 3}, {Counter::C_pipe_2_3, 1}, {Counter::C_pipe_3_0, 1},
      {Counter::C_pipe_3_1, 2}, {Counter::C_pipe_3_2, 1}, {Counter::C_pipe_3_3, 3},
  };
  for (const auto& t : turns) state.counters[static_cast<uint16_t>(t.first)] = t.second;
}

int mana_pixels(const Pixels& pixels, int x, int y, int w, int h) {
  int count = 0;
  for (int yy = y; yy < y + h; ++yy) {
    for (int xx = x; xx < x + w; ++xx) count += pixels[yy * engine::Canvas::kWidth + xx] == swapped(0x4E7F);
  }
  return count;
}

void test_mana_lights_the_grid_and_reaches_the_eye_only_when_solved() {
  engine::GameState state;
  game::ObserverEffects effects;
  effects.reset(false, false);
  effects.set_pipes(state);
  const Pixels scrambled = render(effects);
  snapshot(scrambled, "observer_effects_pipes_scrambled");
  // Il mana entra solo nella prima piastrella e schizza fuori; il condotto verso l'occhio resta secco.
  TEST_ASSERT_GREATER_THAN(0, mana_pixels(scrambled, 32, 224, 32, 32));
  TEST_ASSERT_EQUAL(0, mana_pixels(scrambled, 64, 128, 96, 96));
  TEST_ASSERT_EQUAL(0, mana_pixels(scrambled, 160, 84, 6, 62));

  solve(state);
  effects.set_pipes(state);
  TEST_ASSERT_TRUE(effects.mana_flowing());
  // Il mana sale verso l'occhio un tick alla volta.
  const Pixels starting = render(effects);
  for (int i = 0; i < 16; ++i) effects.update();
  const Pixels solved = render(effects);
  snapshot(solved, "observer_effects_pipes_solved");
  TEST_ASSERT_LESS_THAN(mana_pixels(solved, 160, 84, 6, 62), mana_pixels(starting, 160, 84, 6, 62));
  TEST_ASSERT_GREATER_THAN(100, mana_pixels(solved, 160, 84, 6, 62));
  for (int r = 0; r < 4; ++r) {
    for (int c = 0; c < 4; ++c) {
      const int pixels = mana_pixels(solved, 32 + c * 32, 128 + r * 32, 32, 32);
      if (r == 0 && c == 0) TEST_ASSERT_EQUAL(0, pixels);
      else TEST_ASSERT_GREATER_THAN(0, pixels);
    }
  }
  // Monitor della scrivania: spenti senza mana, accesi con.
  TEST_ASSERT_TRUE(region_differs(scrambled, solved, 184, 95, 100, 20));

  // Rientrando nella stanza già risolta il mana è già arrivato, senza animazione.
  game::ObserverEffects reentered;
  reentered.reset(false, false);
  reentered.set_pipes(state);
  TEST_ASSERT_EQUAL(mana_pixels(solved, 160, 84, 6, 62), mana_pixels(render(reentered), 160, 84, 6, 62));
}

void test_pipe_states_render_identically_in_bands() {
  engine::GameState state;
  game::ObserverEffects effects;
  for (int step = 0; step < 3; ++step) {
    if (step == 1) state.counters[static_cast<uint16_t>(gen::story::Counter::C_pipe_3_0)] = 1;
    if (step == 2) solve(state);
    effects.reset(false, false);
    effects.set_pipes(state);
    for (int i = 0; i < 30; ++i) effects.update();
    const Pixels full = render(effects, 320);
    for (int band_height : {32, 64}) {
      const Pixels bands = render(effects, band_height);
      TEST_ASSERT_EQUAL_UINT16_ARRAY(full.data(), bands.data(), full.size());
    }
  }
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_reveal_narrows_the_eye_and_reentry_keeps_it_narrow);
  RUN_TEST(test_eye_closes_over_time_and_stays_closed_after_reentry);
  RUN_TEST(test_static_moves_but_repeated_draw_does_not_advance_animation);
  RUN_TEST(test_all_states_render_identically_in_full_frame_and_bands);
  RUN_TEST(test_eye_has_balanced_proportions_and_a_complete_blink);
  RUN_TEST(test_mana_lights_the_grid_and_reaches_the_eye_only_when_solved);
  RUN_TEST(test_pipe_states_render_identically_in_bands);
  return UNITY_END();
}
