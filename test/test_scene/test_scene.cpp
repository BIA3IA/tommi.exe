#include <unity.h>

#include "engine/scene.h"
#include "platform/fake/fake_control.h"

namespace {

struct ProbeScene : engine::Scene {
  int entered = 0;
  int exited = 0;
  int updates = 0;
  int presses_seen = 0;

  void enter() override { ++entered; }
  void exit() override { ++exited; }
  void update(const engine::Input& input) override {
    ++updates;
    if (input.pressed(platform::BTN_A)) ++presses_seen;
  }
  void draw(engine::Canvas&) override {}
};

// Input con A appena premuto.
engine::Input pressed_a() {
  engine::Input input;
  platform::fake::set_millis(0);
  platform::fake::set_buttons(platform::BTN_A);
  for (uint32_t ms = 0; ms < 10; ++ms) {
    platform::fake::set_millis(ms);
    input.poll(ms);
  }
  input.update();
  platform::fake::set_buttons(0);
  return input;
}

}  // namespace

void setUp() {}
void tearDown() {}

void test_change_swaps_scene_after_fade_out_and_hides_input() {
  ProbeScene a, b;
  engine::SceneManager scenes;
  scenes.start(&a);
  TEST_ASSERT_EQUAL(1, a.entered);

  const auto input = pressed_a();
  scenes.change(&b, 4);
  for (int i = 0; i < 3; ++i) scenes.update(input);
  TEST_ASSERT_EQUAL_PTR(&a, scenes.current());
  TEST_ASSERT_EQUAL(0, a.presses_seen);  // durante la dissolvenza niente tasti

  scenes.update(input);  // quarto tick: fine dissolvenza in uscita
  TEST_ASSERT_EQUAL(1, a.exited);
  TEST_ASSERT_EQUAL_PTR(&b, scenes.current());
  TEST_ASSERT_EQUAL(1, b.entered);
  TEST_ASSERT_TRUE(scenes.transitioning());

  for (int i = 0; i < 4; ++i) scenes.update(input);
  TEST_ASSERT_FALSE(scenes.transitioning());
  TEST_ASSERT_EQUAL(0, b.presses_seen);

  scenes.update(input);
  TEST_ASSERT_EQUAL(1, b.presses_seen);
}

void test_second_change_during_transition_is_ignored() {
  ProbeScene a, b, c;
  engine::SceneManager scenes;
  scenes.start(&a);
  const engine::Input none;
  scenes.change(&b, 2);
  scenes.change(&c, 2);
  for (int i = 0; i < 4; ++i) scenes.update(none);
  TEST_ASSERT_EQUAL_PTR(&b, scenes.current());
  TEST_ASSERT_EQUAL(0, c.entered);
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_change_swaps_scene_after_fade_out_and_hides_input);
  RUN_TEST(test_second_change_during_transition_is_ignored);
  return UNITY_END();
}
