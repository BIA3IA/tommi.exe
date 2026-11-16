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
  fake::set_touch(false);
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

void test_stylus_tap_reports_point_once() {
  fake::set_touch(true, 120, 80);
  run_ms(40);
  input.update();
  int x = 0, y = 0;
  TEST_ASSERT_TRUE(input.tapped(x, y));
  TEST_ASSERT_EQUAL(120, x);
  TEST_ASSERT_EQUAL(80, y);
  run_ms(33);
  input.update();
  TEST_ASSERT_FALSE(input.tapped(x, y));
}

void test_short_tap_between_ticks_is_kept() {
  fake::set_touch(true, 10, 20);
  run_ms(15);
  fake::set_touch(false);
  run_ms(15);
  input.update();
  int x = 0, y = 0;
  TEST_ASSERT_TRUE(input.tapped(x, y));
  TEST_ASSERT_EQUAL(10, x);
}

void test_stylus_bounce_is_one_tap() {
  fake::set_touch(true, 50, 50);
  run_ms(10);
  fake::set_touch(false);
  run_ms(2);
  fake::set_touch(true, 50, 50);
  run_ms(10);
  input.update();
  int x = 0, y = 0;
  TEST_ASSERT_TRUE(input.tapped(x, y));
  run_ms(33);
  input.update();
  TEST_ASSERT_FALSE(input.tapped(x, y));
}

// Col dito fermo il touch resistivo perde il contatto per qualche millisecondo: resta un solo
// tocco, il punto segue il dito; staccarlo davvero e riappoggiarlo fa un tocco nuovo.
void test_resting_finger_flicker_is_one_touch() {
  int x = 0, y = 0;
  fake::set_touch(true, 100, 120);
  run_ms(20);
  input.update();
  TEST_ASSERT_TRUE(input.tapped(x, y));
  for (int k = 0; k < 5; ++k) {
    fake::set_touch(false);
    run_ms(25);
    fake::set_touch(true, 100 + k * 10, 120);
    run_ms(20);
    input.update();
    TEST_ASSERT_FALSE(input.tapped(x, y));
    TEST_ASSERT_TRUE(input.touching(x, y));
    TEST_ASSERT_EQUAL(100 + k * 10, x);
  }
  fake::set_touch(false);
  run_ms(engine::Input::kTouchReleaseMs + 5);
  input.update();
  TEST_ASSERT_FALSE(input.touching(x, y));
  fake::set_touch(true, 30, 30);
  run_ms(20);
  input.update();
  TEST_ASSERT_TRUE(input.tapped(x, y));
}

void test_added_press_is_local_and_does_not_hold_the_button() {
  const engine::Input confirm = input.with_press(BTN_A);
  TEST_ASSERT_TRUE(confirm.pressed(BTN_A));
  TEST_ASSERT_FALSE(confirm.held(BTN_A));
  TEST_ASSERT_FALSE(input.pressed(BTN_A));
  input.update();
  TEST_ASSERT_FALSE(input.pressed(BTN_A));
}

void test_click_arrives_on_release_and_drag_does_not_click() {
  int x = 0, y = 0;
  fake::set_touch(true, 120, 80);
  run_ms(20);
  input.update();
  TEST_ASSERT_FALSE(input.clicked(x, y));
  TEST_ASSERT_TRUE(input.contacting(x, y));
  fake::set_touch(false);
  run_ms(10);
  input.update();
  TEST_ASSERT_FALSE(input.contacting(x, y));
  run_ms(80);
  input.update();
  TEST_ASSERT_TRUE(input.clicked(x, y));
  TEST_ASSERT_EQUAL(120, x);
  input.update();
  TEST_ASSERT_FALSE(input.clicked(x, y));
  fake::set_touch(true, 120, 80);
  run_ms(20);
  fake::set_touch(true, 160, 80);
  run_ms(20);
  input.update();
  TEST_ASSERT_TRUE(input.dragging(x, y));
  fake::set_touch(false);
  run_ms(90);
  input.update();
  TEST_ASSERT_FALSE(input.clicked(x, y));
}

void test_long_hold_becomes_movement_without_a_click() {
  int x = 0, y = 0;
  fake::set_touch(true, 220, 180);
  run_ms(220);
  input.update();
  TEST_ASSERT_TRUE(input.dragging(x, y));
  fake::set_touch(false);
  run_ms(90);
  input.update();
  TEST_ASSERT_FALSE(input.clicked(x, y));
  TEST_ASSERT_FALSE(input.dragging(x, y));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_short_tap_between_ticks_is_not_lost);
  RUN_TEST(test_bounce_shorter_than_debounce_is_ignored);
  RUN_TEST(test_held_button_reports_press_once);
  RUN_TEST(test_stylus_tap_reports_point_once);
  RUN_TEST(test_short_tap_between_ticks_is_kept);
  RUN_TEST(test_stylus_bounce_is_one_tap);
  RUN_TEST(test_resting_finger_flicker_is_one_touch);
  RUN_TEST(test_added_press_is_local_and_does_not_hold_the_button);
  RUN_TEST(test_click_arrives_on_release_and_drag_does_not_click);
  RUN_TEST(test_long_hold_becomes_movement_without_a_click);
  return UNITY_END();
}
