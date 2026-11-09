#include <unity.h>

#include "engine/input.h"
#include "platform/esp32/usb_controls.h"
#include "platform/fake/fake_control.h"

namespace {

void frame(platform::UsbControls& controls, uint8_t mask, uint32_t now) {
  controls.receive(platform::UsbControls::kStart, now);
  controls.receive(mask, now);
}

}  // namespace

void setUp() {
  platform::fake::set_buttons(0);
  platform::fake::set_touch(false);
}
void tearDown() {}

void test_idle_partial_and_invalid_frames_do_not_press_buttons() {
  platform::UsbControls controls;
  TEST_ASSERT_EQUAL(0, controls.sample(0));
  controls.receive(platform::BTN_A, 10);
  TEST_ASSERT_EQUAL(0, controls.sample(10));
  controls.receive(0xA5, 20);
  TEST_ASSERT_EQUAL(0, controls.sample(21));
  controls.receive(0xFF, 22);
  TEST_ASSERT_EQUAL(0, controls.sample(23));
  controls.receive(0xA5, 30);
  controls.receive(platform::BTN_A, 300);
  TEST_ASSERT_EQUAL(0, controls.sample(300));
  frame(controls, platform::BTN_A | platform::BTN_LEFT, 301);
  TEST_ASSERT_EQUAL(platform::BTN_A | platform::BTN_LEFT, controls.sample(301));
}

void test_heartbeat_holds_keys_and_disconnection_releases_them() {
  platform::UsbControls controls;
  for (uint32_t now = 10; now <= 1010; now += 50) {
    frame(controls, platform::BTN_LEFT, now);
    TEST_ASSERT_EQUAL(platform::BTN_LEFT, controls.sample(now));
  }
  TEST_ASSERT_EQUAL(platform::BTN_LEFT, controls.sample(1259));
  TEST_ASSERT_EQUAL(0, controls.sample(1260));
  TEST_ASSERT_EQUAL(0, controls.sample(1261));
}

void test_press_and_release_during_a_slow_frame_reach_the_input_debounce() {
  platform::UsbControls controls;
  engine::Input input;
  frame(controls, platform::BTN_A, 0);
  frame(controls, 0, 1);
  platform::fake::set_buttons(controls.sample(2));
  input.poll(2);
  input.update();
  TEST_ASSERT_FALSE(input.pressed(platform::BTN_A));
  platform::fake::set_buttons(controls.sample(102));
  input.poll(102);
  input.update();
  TEST_ASSERT_TRUE(input.pressed(platform::BTN_A));
  platform::fake::set_buttons(controls.sample(202));
  input.poll(202);
  input.update();
  TEST_ASSERT_FALSE(input.pressed(platform::BTN_A));
  platform::fake::set_buttons(controls.sample(210));
  input.poll(210);
  input.update();
  TEST_ASSERT_FALSE(input.held(platform::BTN_A));
}

void test_release_does_not_clear_a_different_held_key() {
  platform::UsbControls controls;
  frame(controls, platform::BTN_LEFT | platform::BTN_A, 10);
  controls.sample(10);
  controls.sample(20);
  frame(controls, platform::BTN_LEFT, 100);
  TEST_ASSERT_EQUAL(platform::BTN_LEFT, controls.sample(100));
  frame(controls, 0, 150);
  TEST_ASSERT_EQUAL(0, controls.sample(150));
}

void test_timeout_survives_the_millis_wrap() {
  platform::UsbControls controls;
  frame(controls, platform::BTN_MENU, 0xFFFFFFF0u);
  TEST_ASSERT_EQUAL(platform::BTN_MENU, controls.sample(0x00000010u));
  TEST_ASSERT_EQUAL(0, controls.sample(0x000000EAu));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_idle_partial_and_invalid_frames_do_not_press_buttons);
  RUN_TEST(test_heartbeat_holds_keys_and_disconnection_releases_them);
  RUN_TEST(test_press_and_release_during_a_slow_frame_reach_the_input_debounce);
  RUN_TEST(test_release_does_not_clear_a_different_held_key);
  RUN_TEST(test_timeout_survives_the_millis_wrap);
  return UNITY_END();
}
