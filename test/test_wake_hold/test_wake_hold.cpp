#include <unity.h>

#include "platform/wake_hold.h"

using platform::WakeHold;

void setUp() {}
void tearDown() {}

void test_held_for_three_seconds_wakes_even_through_the_press_bounce() {
  WakeHold hold(1000);
  for (uint32_t t = 1000; t < 1000 + WakeHold::kHoldMs; t += 5) {
    // Lo switch di MENU rimbalza per circa 0,4 s dopo la pressione.
    const bool bouncing = t < 1400 && (t / 20) % 3 == 0;
    TEST_ASSERT_TRUE(hold.update(!bouncing, t) == WakeHold::State::Holding);
  }
  TEST_ASSERT_TRUE(hold.update(true, 1000 + WakeHold::kHoldMs) == WakeHold::State::Awake);
}

void test_a_short_press_goes_back_to_sleep() {
  WakeHold hold(0);
  TEST_ASSERT_TRUE(hold.update(true, 0) == WakeHold::State::Holding);
  TEST_ASSERT_TRUE(hold.update(true, 800) == WakeHold::State::Holding);
  TEST_ASSERT_TRUE(hold.update(false, 805) == WakeHold::State::Holding);
  TEST_ASSERT_TRUE(hold.update(false, 805 + WakeHold::kReleaseMs) == WakeHold::State::Released);
}

void test_released_right_at_three_seconds_does_not_wake() {
  WakeHold hold(0);
  hold.update(true, 2990);
  TEST_ASSERT_TRUE(hold.update(false, WakeHold::kHoldMs) == WakeHold::State::Holding);
  TEST_ASSERT_TRUE(hold.update(false, WakeHold::kHoldMs + WakeHold::kReleaseMs) == WakeHold::State::Released);
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_held_for_three_seconds_wakes_even_through_the_press_bounce);
  RUN_TEST(test_a_short_press_goes_back_to_sleep);
  RUN_TEST(test_released_right_at_three_seconds_does_not_wake);
  return UNITY_END();
}
