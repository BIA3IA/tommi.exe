#include <unity.h>

#include "engine/game_loop.h"
#include "platform/fake/fake_control.h"
#include "platform/platform.h"

namespace fake = platform::fake;

namespace {

constexpr uint32_t kTapDownMs = 60, kTapUpMs = 60;
constexpr int kTaps = 17;
constexpr uint32_t kStart = 1000;

void hold_buttons_for(uint32_t now) {
  const uint32_t t = now - kStart;
  const bool down = t < kTaps * (kTapDownMs + kTapUpMs) && t % (kTapDownMs + kTapUpMs) < kTapDownMs;
  fake::set_buttons(down ? platform::BTN_DOWN : 0);
}

// Disegna lentamente come la scheda (10 ms a fascia, 100 ms a schermata) e intanto il dito batte.
class SlowScene : public engine::Scene {
 public:
  int presses = 0;
  void update(const engine::Input& input) override {
    if (input.pressed(platform::BTN_DOWN)) ++presses;
  }
  void draw(engine::Canvas&) override {
    fake::advance_millis(10);
    hold_buttons_for(platform::millis());
  }
};

}  // namespace

void setUp() {
  fake::set_buttons(0);
  fake::set_touch(false);
  fake::set_millis(kStart);
}
void tearDown() {}

void test_fast_taps_survive_slow_frames() {
  engine::GameLoop loop;
  TEST_ASSERT_TRUE(loop.begin());
  SlowScene scene;
  loop.scenes().start(&scene);
  while (platform::millis() - kStart < kTaps * (kTapDownMs + kTapUpMs) + 500) {
    hold_buttons_for(platform::millis());
    loop.step();
    fake::advance_millis(1);
  }
  TEST_ASSERT_EQUAL(kTaps, scene.presses);
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_fast_taps_survive_slow_frames);
  return UNITY_END();
}
