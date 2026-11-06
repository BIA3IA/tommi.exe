#include <unity.h>

#include "../support/story_harness.h"

using namespace harness;

namespace {
void set(engine::GameState& state, const char* name) {
  for (size_t i = 0; i < gen::story::kFlagCount; ++i) {
    if (std::strcmp(gen::story::kFlagNames[i].name, name) == 0) state.flags[gen::story::kFlagNames[i].id] = true;
  }
}
void hold(uint8_t buttons) {
  fake::set_buttons(buttons);
  for (int ms = 0; ms < 33; ++ms) input.poll(++now);
  input.update();
  scenes.update(input);
}
}
void setUp() { input = engine::Input(); fake::set_buttons(0); }
void tearDown() {}

void test_floor_decorations_have_solid_footprints() {
  const auto* map = gen::map::find("LIBRARY");
  struct Prop { int x,y,w,h; const char* name; };
  const Prop props[] = {{4,216,32,64,"scala"},{64,256,64,32,"libri ovest"},{320,256,64,32,"libri est"},
                        {32,96,32,32,"leggio"},{32,192,32,32,"carrello"}};
  for (const auto& prop : props) for (int y = prop.y; y < prop.y + prop.h; ++y) {
    for (int x = prop.x; x < prop.x + prop.w; ++x) {
      bool solid = map->solid[y/32*15+x/32];
      for (int i = 0; !solid && i < map->object_count; ++i) {
        const auto& wall=map->objects[i];
        solid = wall.kind == gen::map::Kind::Wall && x>=wall.x && x<wall.x+wall.w && y>=wall.y && y<wall.y+wall.h;
      }
      TEST_ASSERT_TRUE_MESSAGE(solid,prop.name);
    }
  }
}

void test_player_cannot_walk_onto_book_piles() {
  for (int x : {96,352}) {
    engine::GameState state;
    set(state,"seen_library_arrival");
    game::StoryRoom room(scenes,state,synth);
    room.start_in("LIBRARY","from_hub");scenes.start(&room);
    room.player().place(x,240);
    for (int i=0;i<15;++i) hold(platform::BTN_DOWN);
    TEST_ASSERT_LESS_OR_EQUAL(256,room.player().y());
    TEST_ASSERT_GREATER_OR_EQUAL(253,room.player().y());
  }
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
  RUN_TEST(test_floor_decorations_have_solid_footprints);
  RUN_TEST(test_player_cannot_walk_onto_book_piles);
  RUN_TEST(test_exit_farewell_fires_before_the_visible_threshold);
  return UNITY_END();
}
