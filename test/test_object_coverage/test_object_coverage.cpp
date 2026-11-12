#include <unity.h>

#include <string>

#include "../support/story_harness.h"

using namespace harness;

namespace {

class Probe : public game::StoryRoom {
 public:
  using StoryRoom::StoryRoom;
  std::string last_script;

 protected:
  void on_script(const char* script) override {
    last_script = script;
    StoryRoom::on_script(script);
  }
};

}  // namespace

void setUp() { input = engine::Input(); fake::set_buttons(0); }
void tearDown() {}

// Gli oggetti che prima erano solo disegnati: ognuno risponde da dove lo guardi stando sul pavimento.
void test_every_drawn_object_answers() {
  using engine::Facing;
  struct Spot { const char* room; const char* spawn; int x, y; Facing facing; const char* script; };
  const Spot spots[] = {
      {"HUB", "start", 64, 108, Facing::Up, "hub_bench"},
      {"HUB", "start", 432, 108, Facing::Up, "hub_g5"},
      {"HUB", "start", 360, 130, Facing::Right, "hub_gpus"},
      {"HUB", "start", 204, 80, Facing::Up, "hub_seals"},
      {"HUB", "start", 276, 80, Facing::Up, "hub_seals"},
      {"STATION", "from_hub", 170, 110, Facing::Up, "station_poster"},
      {"STATION", "from_hub", 362, 150, Facing::Up, "station_big_puddle"},
      {"OBSERVER", "from_hub", 48, 80, Facing::Left, "observer_din"},
      {"OBSERVER", "from_hub", 432, 80, Facing::Right, "observer_farore"},
      {"OBSERVER", "from_hub", 240, 214, Facing::Up, "observer_chair"},
      {"AULA", "from_hub", 100, 70, Facing::Up, "aula_board"},
      {"HUB", "start", 380, 74, Facing::Up, "hub_polinetwork"},
      {"HUB", "start", 362, 98, Facing::Up, "hub_polinetwork"},
      {"LIBRARY", "from_hub", 438, 246, Facing::Right, "library_polinetwork"},
      {"OBSERVER", "from_hub", 144, 74, Facing::Up, "observer_polinetwork"},
  };
  for (const Spot& s : spots) {
    engine::GameState state;
    for (const char* f : {"seen_hub_arrival", "seen_library_arrival", "seen_station_arrival", "seen_observer_arrival",
                          "seen_aula_arrival"}) {
      set(state, f);
    }
    Probe room(scenes, state, synth);
    TEST_ASSERT_TRUE(room.start_in(s.room, s.spawn));
    scenes.start(&room);
    tick();
    room.player().place(s.x, s.y);
    room.player().face(s.facing);
    tick(platform::BTN_A);
    TEST_ASSERT_EQUAL_STRING_MESSAGE(s.script, room.last_script.c_str(), s.script);
    TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, nullptr, 0));
  }
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_every_drawn_object_answers);
  return UNITY_END();
}
