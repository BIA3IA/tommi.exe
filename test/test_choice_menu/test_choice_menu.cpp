#include <unity.h>

#include "../support/frame_harness.h"
#include "engine/choice_menu.h"
#include "engine/dialog_box.h"
#include "engine/font.h"
#include "platform/fake/fake_control.h"

using harness::Frame;

namespace {

namespace fake = platform::fake;
engine::Input input;

void press(engine::ChoiceMenu& menu, platform::Button button) {
  fake::set_buttons(button);
  for (int ms = 0; ms < 15; ++ms) {
    fake::advance_millis(1);
    input.poll(platform::millis());
  }
  fake::set_buttons(0);
  for (int ms = 0; ms < 15; ++ms) {
    fake::advance_millis(1);
    input.poll(platform::millis());
  }
  input.update();
  menu.update(input);
}

Frame render(const engine::ChoiceMenu& menu) {
  return harness::capture([&](engine::Canvas& canvas) { menu.draw(canvas); });
}

int glyph_pixels(const char* text) {
  LGFX_Sprite band;
  band.setColorDepth(16);
  band.createSprite(engine::Canvas::kWidth, 32);
  engine::Canvas canvas(band, 0);
  canvas.fill(TFT_BLACK);
  engine::Font::draw_text(canvas, 0, 4, text, TFT_WHITE, engine::DialogBox::kTextScale);
  int count = 0;
  for (int y = 0; y < 32; ++y) {
    for (int x = 0; x < engine::Canvas::kWidth; ++x) count += canvas.row(y)[x] == 0xFFFF;
  }
  return count;
}

void assert_complete_second_label(const engine::ChoiceMenu& menu, const char* text, bool on_top) {
  const Frame frame = render(menu);
  const int left = engine::DialogBox::kX;
  const int top = on_top ? engine::DialogBox::kTopY : engine::DialogBox::kBottomY;
  const int right = left + engine::DialogBox::kWidth;
  const int bottom = top + engine::DialogBox::kHeight;
  int white = 0;
  for (int y = 0; y < engine::Canvas::kHeight; ++y) {
    for (int x = 0; x < engine::Canvas::kWidth; ++x) {
      const uint16_t pixel = frame[y * engine::Canvas::kWidth + x];
      if (x < left || x >= right || y < top || y >= bottom) TEST_ASSERT_EQUAL_HEX16(0, pixel);
      if (x >= left + 4 && x < right - 4 && y >= top + 4 && y < bottom - 4) white += pixel == 0xFFFF;
    }
  }
  TEST_ASSERT_EQUAL(glyph_pixels(text), white);
}

void assert_vertical_navigation(engine::ChoiceMenu& menu) {
  press(menu, platform::BTN_RIGHT);
  TEST_ASSERT_EQUAL(0, menu.selected());
  press(menu, platform::BTN_DOWN);
  TEST_ASSERT_EQUAL(1, menu.selected());
  press(menu, platform::BTN_LEFT);
  TEST_ASSERT_EQUAL(1, menu.selected());
  press(menu, platform::BTN_UP);
  TEST_ASSERT_EQUAL(0, menu.selected());
}

}  // namespace

void setUp() {
  input = engine::Input();
  fake::set_buttons(0);
  fake::set_touch(false);
  fake::set_millis(1000);
}
void tearDown() {}

void test_two_short_choices_remain_horizontal() {
  const char* texts[] = {"SÌ", "NON ORA"};
  engine::ChoiceMenu menu;
  menu.open(texts, 2, false);
  assert_complete_second_label(menu, texts[1], false);
  press(menu, platform::BTN_DOWN);
  TEST_ASSERT_EQUAL(0, menu.selected());
  press(menu, platform::BTN_RIGHT);
  TEST_ASSERT_EQUAL(1, menu.selected());
  press(menu, platform::BTN_UP);
  TEST_ASSERT_EQUAL(1, menu.selected());
  press(menu, platform::BTN_LEFT);
  TEST_ASSERT_EQUAL(0, menu.selected());
  press(menu, platform::BTN_A);
  TEST_ASSERT_FALSE(menu.is_open());
}

void test_long_second_choice_is_complete_inside_both_dialog_positions() {
  const char* texts[] = {"LA PIOGGIA", "IL DISEGNO DEL GATTO"};
  for (bool on_top : {false, true}) {
    engine::ChoiceMenu menu;
    menu.open(texts, 2, on_top);
    assert_complete_second_label(menu, texts[1], on_top);
  }
}

void test_a_long_label_in_either_column_uses_vertical_navigation() {
  const char* texts[] = {"SÌ", "IL DISEGNO DEL GATTO"};
  for (int i = 0; i < 2; ++i) {
    engine::ChoiceMenu menu;
    menu.open(texts, 2, true);
    assert_vertical_navigation(menu);
    const char* swap = texts[0];
    texts[0] = texts[1];
    texts[1] = swap;
  }
}

void test_label_at_column_width_stays_horizontal() {
  const char* texts[] = {"SÌ", "AAAAAAAAAAAAAAI"};
  TEST_ASSERT_EQUAL(176, engine::Font::text_width(texts[1]) * engine::DialogBox::kTextScale);
  engine::ChoiceMenu menu;
  menu.open(texts, 2, true);
  assert_complete_second_label(menu, texts[1], true);
  press(menu, platform::BTN_RIGHT);
  TEST_ASSERT_EQUAL(1, menu.selected());
}

void test_label_just_over_column_width_uses_vertical_navigation() {
  const char* texts[] = {"SÌ", "AAAAAAAAAAAAAAI!"};
  TEST_ASSERT_EQUAL(180, engine::Font::text_width(texts[1]) * engine::DialogBox::kTextScale);
  engine::ChoiceMenu menu;
  menu.open(texts, 2, true);
  assert_complete_second_label(menu, texts[1], true);
  assert_vertical_navigation(menu);
}

void test_accented_utf8_width_is_measured_in_glyphs() {
  const char* texts[] = {"SÌ", "ÈÈÈÈÈÈÈÈÈÈÈÈÈÈÈÈ"};
  TEST_ASSERT_EQUAL(160, engine::Font::text_width(texts[1]) * engine::DialogBox::kTextScale);
  engine::ChoiceMenu menu;
  menu.open(texts, 2, false);
  assert_complete_second_label(menu, texts[1], false);
  press(menu, platform::BTN_RIGHT);
  TEST_ASSERT_EQUAL(1, menu.selected());
}

void test_accented_utf8_over_column_width_uses_vertical_navigation() {
  const char* texts[] = {"SÌ", "ÈÈÈÈÈÈÈÈÈÈÈÈÈÈÈÈÈÈ"};
  TEST_ASSERT_EQUAL(180, engine::Font::text_width(texts[1]) * engine::DialogBox::kTextScale);
  engine::ChoiceMenu menu;
  menu.open(texts, 2, false);
  assert_complete_second_label(menu, texts[1], false);
  assert_vertical_navigation(menu);
}

void test_three_and_four_choices_remain_vertical() {
  const char* texts[] = {"A", "B", "C", "D"};
  for (int count : {3, 4}) {
    engine::ChoiceMenu menu;
    menu.open(texts, count, false);
    assert_vertical_navigation(menu);
  }
}

// Con più di quattro opzioni il riquadro mostra quattro righe e scorre con il cursore.
void test_long_lists_scroll_with_the_cursor() {
  const char* texts[] = {"1", "2", "3", "4", "5", "LASCIA STARE"};
  engine::ChoiceMenu menu;
  menu.open(texts, 6, false);
  const Frame top = render(menu);
  for (int i = 0; i < 3; ++i) press(menu, platform::BTN_DOWN);
  TEST_ASSERT_EQUAL(3, menu.selected());
  TEST_ASSERT_EQUAL(0, menu.first_visible());
  press(menu, platform::BTN_DOWN);
  TEST_ASSERT_EQUAL(4, menu.selected());
  TEST_ASSERT_EQUAL(1, menu.first_visible());
  for (int i = 0; i < 4; ++i) press(menu, platform::BTN_DOWN);
  TEST_ASSERT_EQUAL(5, menu.selected());
  TEST_ASSERT_EQUAL(2, menu.first_visible());
  const Frame bottom = render(menu);
  TEST_ASSERT_FALSE(top == bottom);
  for (int i = 0; i < 4; ++i) press(menu, platform::BTN_UP);
  TEST_ASSERT_EQUAL(1, menu.selected());
  TEST_ASSERT_EQUAL(1, menu.first_visible());
  press(menu, platform::BTN_UP);
  TEST_ASSERT_EQUAL(0, menu.first_visible());
  TEST_ASSERT_TRUE(top == render(menu));
  press(menu, platform::BTN_A);
  TEST_ASSERT_FALSE(menu.is_open());
  TEST_ASSERT_EQUAL(0, menu.selected());
}

// Le frecce compaiono solo dal lato in cui ci sono altre opzioni.
void test_scroll_arrows_show_only_where_more_options_wait() {
  const char* texts[] = {"1", "2", "3", "4", "5"};
  const int x0 = engine::DialogBox::kX + engine::DialogBox::kWidth - 40;
  const int top = engine::DialogBox::kBottomY;
  auto white_in = [&](const Frame& f, int y0, int y1) {
    int n = 0;
    for (int y = top + y0; y < top + y1; ++y) {
      for (int x = x0; x < x0 + 24; ++x) n += f[y * engine::Canvas::kWidth + x] == 0xFFFF;
    }
    return n;
  };
  engine::ChoiceMenu menu;
  menu.open(texts, 5, false);
  Frame f = render(menu);
  TEST_ASSERT_EQUAL(0, white_in(f, 8, 20));
  TEST_ASSERT_GREATER_THAN(0, white_in(f, 80, 92));
  for (int i = 0; i < 4; ++i) press(menu, platform::BTN_DOWN);
  f = render(menu);
  TEST_ASSERT_GREATER_THAN(0, white_in(f, 8, 20));
  TEST_ASSERT_EQUAL(0, white_in(f, 80, 92));

  const char* four[] = {"1", "2", "3", "4"};
  menu.open(four, 4, false);
  f = render(menu);
  TEST_ASSERT_EQUAL(0, white_in(f, 8, 20));
  TEST_ASSERT_EQUAL(0, white_in(f, 80, 92));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_two_short_choices_remain_horizontal);
  RUN_TEST(test_long_second_choice_is_complete_inside_both_dialog_positions);
  RUN_TEST(test_a_long_label_in_either_column_uses_vertical_navigation);
  RUN_TEST(test_label_at_column_width_stays_horizontal);
  RUN_TEST(test_label_just_over_column_width_uses_vertical_navigation);
  RUN_TEST(test_accented_utf8_width_is_measured_in_glyphs);
  RUN_TEST(test_accented_utf8_over_column_width_uses_vertical_navigation);
  RUN_TEST(test_three_and_four_choices_remain_vertical);
  RUN_TEST(test_long_lists_scroll_with_the_cursor);
  RUN_TEST(test_scroll_arrows_show_only_where_more_options_wait);
  return UNITY_END();
}
