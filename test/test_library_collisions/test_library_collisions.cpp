#include <unity.h>

#include <string>

#include "../support/story_harness.h"

using namespace harness;

namespace {
bool lies_on_the_floor(const gen::map::Object& object) {
  return std::strcmp(object.name, "bia_clip") == 0 || std::strcmp(object.name, "library_spellbook") == 0;
}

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
}
void setUp() { input = engine::Input(); fake::set_buttons(0); }
void tearDown() {}

// Ogni mobile disegnato da library_scenery.cpp: nessuno si può calpestare.
void test_every_drawn_prop_has_a_solid_footprint() {
  const auto* map = gen::map::find("LIBRARY");
  struct Prop { int x, y, w, h; const char* name; };
  const Prop props[] = {
      {32, 0, 416, 64, "scaffali"},     {224, 64, 32, 32, "registro"},  {96, 128, 32, 32, "leggio A"},
      {224, 128, 32, 32, "leggio B"},   {352, 128, 32, 32, "leggio C"}, {32, 96, 32, 32, "leggio istruzioni"},
      {32, 192, 32, 32, "carrello"},    {352, 224, 32, 32, "schedario"}, {448, 64, 32, 96, "parete est"},
      {448, 224, 32, 96, "parete est sud"}, {0, 0, 32, 320, "parete ovest"}, {0, 288, 480, 32, "parete sud"},
  };
  for (const auto& prop : props) {
    for (int y = prop.y; y < prop.y + prop.h; ++y) {
      for (int x = prop.x; x < prop.x + prop.w; ++x) TEST_ASSERT_TRUE_MESSAGE(solid_at(*map, x, y), prop.name);
    }
  }
  // I mobili interattivi sono solidi in tutto il riquadro. Occhiali e libro sono piccoli: lì è solido
  // solo il disegno, e il riquadro più largo serve a leggerli da accanto.
  int floor_objects = 0;
  for (int i = 0; i < map->object_count; ++i) {
    const auto& o = map->objects[i];
    if (o.kind != gen::map::Kind::Interact) continue;
    if (lies_on_the_floor(o)) {
      ++floor_objects;
      continue;
    }
    const int top = std::strcmp(o.name, "library_catalogue") == 0 ? 224 : o.y;
    for (int y = top; y < o.y + o.h; ++y) {
      for (int x = o.x; x < o.x + o.w; ++x) TEST_ASSERT_TRUE_MESSAGE(solid_at(*map, x, y), o.script);
    }
  }
  TEST_ASSERT_EQUAL(2, floor_objects);
}

// Molletta e libro stanno per terra: non ci si cammina sopra, si leggono da accanto.
// Raccolta la molletta, dove era si passa.
void test_clip_and_spellbook_block_feet_and_are_read_from_beside_them() {
  const auto* map = gen::map::find("LIBRARY");
  struct Approach { const char* name; int x, y, stop_x; };
  const Approach approaches[] = {{"bia_clip", 136, 268, 145}, {"library_spellbook", 218, 250, 230}};
  for (const auto& approach : approaches) {
    const gen::map::Object* prop = nullptr;
    for (int i = 0; i < map->object_count; ++i) {
      if (std::strcmp(map->objects[i].name, approach.name) == 0) prop = &map->objects[i];
    }
    TEST_ASSERT_NOT_NULL_MESSAGE(prop, approach.name);
    for (bool collected : {false, true}) {
      const bool clip = std::strcmp(approach.name, "bia_clip") == 0;
      if (collected && !clip) continue;
      engine::GameState state;
      set(state, "seen_library_arrival");
      if (collected) set(state, "bia_clip_found");
      Probe room(scenes, state, synth);
      TEST_ASSERT_TRUE(room.start_in("LIBRARY", "from_hub"));
      scenes.start(&room);
      room.player().place(approach.x, approach.y);
      for (int tick = 0; tick < 20; ++tick) hold(platform::BTN_RIGHT);
      TEST_ASSERT_EQUAL(approach.y, room.player().y());
      if (collected) {
        TEST_ASSERT_GREATER_THAN_MESSAGE(prop->x + prop->w, room.player().x(), "raccolti, il passaggio è libero");
        continue;
      }
      TEST_ASSERT_EQUAL_MESSAGE(approach.stop_x, room.player().x(), approach.name);
      tick(platform::BTN_A);
      TEST_ASSERT_EQUAL_STRING(prop->script, room.last_script.c_str());
      TEST_ASSERT_TRUE(room.script_running());
    }
  }
}

// Lungo il muro sud, a parte molletta e libro per terra, non c'è niente: si cammina fino al bordo.
void test_south_edge_is_free_up_to_the_wall() {
  for (int x : {64, 96, 128, 340, 400}) {
    engine::GameState state;
    set(state, "seen_library_arrival");
    game::StoryRoom room(scenes, state, synth);
    room.start_in("LIBRARY", "from_hub");
    scenes.start(&room);
    room.player().place(x, 236);
    for (int i = 0; i < 40; ++i) hold(platform::BTN_DOWN);
    TEST_ASSERT_GREATER_OR_EQUAL_MESSAGE(286, room.player().y(), "fino al muro");
    TEST_ASSERT_LESS_OR_EQUAL(288, room.player().y());
    TEST_ASSERT_EQUAL(x, room.player().x());
  }
}

// Lo schedario è in mezzo alla sala: lo si aggira, e nell'angolo sud-est c'è solo il muro.
void test_catalogue_stands_free_of_the_east_wall() {
  engine::GameState state;
  set(state, "seen_library_arrival");
  game::StoryRoom room(scenes, state, synth);
  room.start_in("LIBRARY", "from_hub");
  scenes.start(&room);
  room.player().place(320, 236);
  for (int i = 0; i < 15; ++i) hold(platform::BTN_RIGHT);
  TEST_ASSERT_EQUAL(341, room.player().x());
  room.player().place(400, 280);
  for (int i = 0; i < 15; ++i) hold(platform::BTN_RIGHT);
  TEST_ASSERT_EQUAL(436, room.player().x());
}

void test_exit_farewell_fires_before_the_visible_threshold() {
  engine::GameState state;
  set(state,"seen_library_arrival");set(state,"memory_1");
  game::StoryRoom room(scenes,state,synth);
  room.start_in("LIBRARY","from_hub");scenes.start(&room);
  room.player().place(424,200);
  for(int i=0;i<10 && !room.script_running();++i) hold(platform::BTN_RIGHT);
  TEST_ASSERT_TRUE(room.script_running());
  TEST_ASSERT_EQUAL_STRING("LIBRARY",room.room()->name);
  TEST_ASSERT_GREATER_OR_EQUAL(0,play(room,nullptr,0));
  TEST_ASSERT_EQUAL(1,flag(state,"seen_library_exit"));
  bool left=false;
  for(int i=0;i<30;++i) {
    if(std::strcmp(room.room()->name,"LIBRARY")!=0) {left=true;break;}
    TEST_ASSERT_LESS_OR_EQUAL(engine::Canvas::kWidth,room.player().x()-room.player().sheet()->anchor_x+room.player().sheet()->frame_w);
    hold(platform::BTN_RIGHT);
  }
  TEST_ASSERT_TRUE(left);
  TEST_ASSERT_EQUAL_STRING("HUB",room.room()->name);
}
int main(int,char**) {
  UNITY_BEGIN();
  RUN_TEST(test_every_drawn_prop_has_a_solid_footprint);
  RUN_TEST(test_clip_and_spellbook_block_feet_and_are_read_from_beside_them);
  RUN_TEST(test_south_edge_is_free_up_to_the_wall);
  RUN_TEST(test_catalogue_stands_free_of_the_east_wall);
  RUN_TEST(test_exit_farewell_fires_before_the_visible_threshold);
  return UNITY_END();
}
