#include <unity.h>

#include "engine/input.h"
#include "platform/fake/fake_control.h"

using platform::BTN_A;
using platform::BTN_LEFT;
namespace fake = platform::fake;

namespace {

engine::Input input;

// Simula `ms` millisecondi di loop, chiamando poll() ogni millisecondo.
void run_ms(uint32_t ms) {
  for (uint32_t i = 0; i < ms; ++i) {
    fake::advance_millis(1);
    input.poll(platform::millis());
  }
}

}  // namespace

void setUp() {
  input = engine::Input();
  fake::set_buttons(0);
  fake::set_millis(1000);
}

void tearDown() {}

void test_short_tap_between_ticks_is_not_lost() {
  fake::set_buttons(BTN_A);
  run_ms(15);
  fake::set_buttons(0);
  run_ms(15);
  input.update();
  TEST_ASSERT_TRUE(input.pressed(BTN_A));
  TEST_ASSERT_FALSE(input.held(BTN_A));
  input.update();
  TEST_ASSERT_FALSE(input.pressed(BTN_A));
}

void test_bounce_shorter_than_debounce_is_ignored() {
  fake::set_buttons(BTN_A);
  run_ms(2);
  fake::set_buttons(0);
  run_ms(20);
  input.update();
  TEST_ASSERT_FALSE(input.pressed(BTN_A));
}

void test_held_button_reports_press_once() {
  fake::set_buttons(BTN_LEFT);
  run_ms(40);
  input.update();
  TEST_ASSERT_TRUE(input.pressed(BTN_LEFT));
  TEST_ASSERT_TRUE(input.held(BTN_LEFT));
  run_ms(33);
  input.update();
  TEST_ASSERT_FALSE(input.pressed(BTN_LEFT));
  TEST_ASSERT_TRUE(input.held(BTN_LEFT));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_short_tap_between_ticks_is_not_lost);
  RUN_TEST(test_bounce_shorter_than_debounce_is_ignored);
  RUN_TEST(test_held_button_reports_press_once);
  return UNITY_END();
}
