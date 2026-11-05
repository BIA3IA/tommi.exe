#include <unity.h>

#include "engine/dialog_box.h"
#include "platform/fake/fake_control.h"

namespace fake = platform::fake;

namespace {

engine::Input input;
uint32_t now = 0;

// Un tick di gioco con i tasti indicati premuti per tutto il tick.
void tick(engine::DialogBox& box, uint8_t buttons = 0) {
  fake::set_buttons(buttons);
  for (int ms = 0; ms < 33; ++ms) input.poll(++now);
  fake::set_buttons(0);
  for (int ms = 0; ms < 10; ++ms) input.poll(++now);
  input.update();
  box.update(input);
}

engine::DialogBox::Line line(const char* text) {
  engine::DialogBox::Line l;
  l.text = text;
  l.asterisk = false;
  return l;
}

}  // namespace

void setUp() { input = engine::Input(); }
void tearDown() {}

void test_letters_appear_one_per_tick_at_speed_one() {
  engine::DialogBox box;
  box.open(line("abc"));
  tick(box);
  TEST_ASSERT_EQUAL_UINT32('a', box.letter_this_tick());
  tick(box);
  TEST_ASSERT_EQUAL_UINT32('b', box.letter_this_tick());
  TEST_ASSERT_FALSE(box.page_complete());
  tick(box);
  TEST_ASSERT_TRUE(box.page_complete());
}

void test_b_completes_page_and_a_closes() {
  engine::DialogBox box;
  box.open(line("una frase abbastanza lunga"));
  tick(box);
  tick(box, platform::BTN_B);
  TEST_ASSERT_TRUE(box.page_complete());
  TEST_ASSERT_TRUE(box.is_open());
  tick(box, platform::BTN_A);
  TEST_ASSERT_FALSE(box.is_open());
}

void test_a_does_not_skip_while_typing() {
  engine::DialogBox box;
  box.open(line("abcdef"));
  tick(box, platform::BTN_A);
  TEST_ASSERT_FALSE(box.page_complete());
  TEST_ASSERT_TRUE(box.is_open());
}

void test_explicit_pause_holds_next_letter() {
  engine::DialogBox box;
  box.open(line("a{p:100}b"));  // 100 ms = 3 tick
  tick(box);
  TEST_ASSERT_EQUAL_UINT32('a', box.letter_this_tick());
  for (int i = 0; i < 3; ++i) {
    tick(box);
    TEST_ASSERT_EQUAL_UINT32(0, box.letter_this_tick());
  }
  tick(box);
  TEST_ASSERT_EQUAL_UINT32('b', box.letter_this_tick());
}

void test_a_advances_through_pages() {
  engine::DialogBox box;
  box.open(line("uno\ndue\ntre\nquattro"));
  tick(box, platform::BTN_B);
  tick(box, platform::BTN_A);
  TEST_ASSERT_TRUE(box.is_open());
  TEST_ASSERT_FALSE(box.page_complete());
  tick(box, platform::BTN_B);
  tick(box, platform::BTN_A);
  TEST_ASSERT_FALSE(box.is_open());
}

void test_empty_text_closes_with_a() {
  engine::DialogBox box;
  box.open(line(""));
  TEST_ASSERT_TRUE(box.page_complete());
  tick(box, platform::BTN_A);
  TEST_ASSERT_FALSE(box.is_open());
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_letters_appear_one_per_tick_at_speed_one);
  RUN_TEST(test_b_completes_page_and_a_closes);
  RUN_TEST(test_a_does_not_skip_while_typing);
  RUN_TEST(test_explicit_pause_holds_next_letter);
  RUN_TEST(test_a_advances_through_pages);
  RUN_TEST(test_empty_text_closes_with_a);
  return UNITY_END();
}
