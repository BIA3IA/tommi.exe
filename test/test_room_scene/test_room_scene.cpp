#include <unity.h>

#include <cstring>

#include "engine/room_scene.h"
#include "platform/fake/fake_control.h"

namespace fake = platform::fake;

namespace {

engine::SceneManager scenes;
engine::Input input;
uint32_t now = 0;

class ProbeRoom : public engine::RoomScene {
 public:
  ProbeRoom() : RoomScene(scenes, gen::img::sprites_tommi) {}
  const char* last_script = nullptr;

 protected:
  void on_script(const char* script) override {
    last_script = script;
    engine::DialogBox::Line line;
    line.text = "ciao";
    say(line);
  }
};

void tick(uint8_t buttons = 0) {
  fake::set_buttons(buttons);
  for (int ms = 0; ms < 33; ++ms) input.poll(++now);
  input.update();
  scenes.update(input);
}

void release() {
  fake::set_buttons(0);
  for (int ms = 0; ms < 10; ++ms) input.poll(++now);
}

void hold(uint8_t buttons, int ticks) {
  for (int i = 0; i < ticks; ++i) tick(buttons);
  release();
}

}  // namespace

void setUp() {
  input = engine::Input();
  fake::set_buttons(0);
}
void tearDown() {}

void test_walls_stop_the_player() {
  ProbeRoom room;
  TEST_ASSERT_TRUE(room.start_in("HUB", "start"));
  scenes.start(&room);
  hold(platform::BTN_UP, 200);
  const int y = room.player().y();
  TEST_ASSERT_GREATER_THAN(64, y);  // le due file di muro in alto sono solide
}

void test_talking_to_bia_opens_dialogue_and_blocks_movement() {
  ProbeRoom room;
  room.start_in("HUB", "start");
  scenes.start(&room);
  hold(platform::BTN_LEFT, 40);
  hold(platform::BTN_UP, 60);
  hold(platform::BTN_A, 1);
  TEST_ASSERT_NOT_NULL(room.last_script);
  TEST_ASSERT_EQUAL_STRING("bia_hub", room.last_script);
  TEST_ASSERT_TRUE(room.dialog().is_open());

  LGFX_Sprite band;
  band.setColorDepth(16);
  band.createSprite(engine::Canvas::kWidth, 32);
  engine::Canvas canvas(band, 208);
  room.draw(canvas);
  const uint16_t* row = canvas.row(209);
  TEST_ASSERT_EQUAL_HEX16(0xFFFF, row[engine::DialogBox::kX + 1]);  // bordo bianco del box

  const int x = room.player().x();
  hold(platform::BTN_LEFT, 10);
  TEST_ASSERT_EQUAL(x, room.player().x());

  hold(platform::BTN_B, 1);
  hold(platform::BTN_A, 1);
  TEST_ASSERT_FALSE(room.dialog().is_open());
  hold(platform::BTN_RIGHT, 10);
  TEST_ASSERT_NOT_EQUAL(x, room.player().x());
}

void test_exit_moves_to_the_library() {
  ProbeRoom room;
  room.start_in("HUB", "start");
  scenes.start(&room);
  hold(platform::BTN_UP, 12);
  hold(platform::BTN_LEFT, 120);
  for (int i = 0; i < 40; ++i) tick();
  TEST_ASSERT_EQUAL_STRING("LIBRARY", room.room()->name);
}

void test_a_on_the_cat_runs_its_script() {
  ProbeRoom room;
  room.start_in("HUB", "start");
  scenes.start(&room);
  hold(platform::BTN_RIGHT, 15);  // il gatto sta a destra del punto di partenza: ci si ferma contro di lui
  hold(platform::BTN_A, 1);
  TEST_ASSERT_NOT_NULL(room.last_script);
  TEST_ASSERT_EQUAL_STRING("cat_interact", room.last_script);
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_walls_stop_the_player);
  RUN_TEST(test_talking_to_bia_opens_dialogue_and_blocks_movement);
  RUN_TEST(test_exit_moves_to_the_library);
  RUN_TEST(test_a_on_the_cat_runs_its_script);
  return UNITY_END();
}
