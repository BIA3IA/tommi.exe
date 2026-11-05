#include <unity.h>

#include "platform/platform.h"
#include "platform/fake/fake_control.h"

void setUp() { platform::init(); }
void tearDown() {}

void test_led_starts_off() {
  TEST_ASSERT_EQUAL_HEX32(0, platform::fake::led_rgb());
}

void test_led_preserves_each_rgb_intensity() {
  platform::set_led(255, 0, 0);
  TEST_ASSERT_EQUAL_HEX32(0xFF0000, platform::fake::led_rgb());
  platform::set_led(0, 255, 0);
  TEST_ASSERT_EQUAL_HEX32(0x00FF00, platform::fake::led_rgb());
  platform::set_led(0, 0, 255);
  TEST_ASSERT_EQUAL_HEX32(0x0000FF, platform::fake::led_rgb());
  platform::set_led(153, 51, 204);
  TEST_ASSERT_EQUAL_HEX32(0x9933CC, platform::fake::led_rgb());
  platform::set_led(1, 127, 254);
  TEST_ASSERT_EQUAL_HEX32(0x017FFE, platform::fake::led_rgb());
}

void test_led_off_and_init_clear_the_previous_color() {
  platform::set_led(255, 255, 255);
  platform::set_led(0, 0, 0);
  TEST_ASSERT_EQUAL_HEX32(0, platform::fake::led_rgb());
  platform::set_led(255, 255, 255);
  platform::init();
  TEST_ASSERT_EQUAL_HEX32(0, platform::fake::led_rgb());
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_led_starts_off);
  RUN_TEST(test_led_preserves_each_rgb_intensity);
  RUN_TEST(test_led_off_and_init_clear_the_previous_color);
  return UNITY_END();
}
