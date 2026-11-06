#include <unity.h>

#include <vector>

#include "engine/choice_menu.h"
#include "engine/dialog_box.h"
#include "engine/font.h"
#include "platform/fake/fake_control.h"

namespace {

namespace fake = platform::fake;
using Frame = std::vector<uint16_t>;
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
  Frame frame(engine::Canvas::kWidth * engine::Canvas::kHeight);
  LGFX_Sprite band;
  band.setColorDepth(16);
  band.createSprite(engine::Canvas::kWidth, 32);
  for (int top = 0; top < engine::Canvas::kHeight; top += 32) {
    engine::Canvas canvas(band, top);
    canvas.fill(TFT_BLACK);
    menu.draw(canvas);
    for (int y = top; y < top + 32; ++y) {
      for (int x = 0; x < engine::Canvas::kWidth; ++x) frame[y * engine::Canvas::kWidth + x] = canvas.row(y)[x];
    }
  }
  return frame;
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
  return UNITY_END();
}
