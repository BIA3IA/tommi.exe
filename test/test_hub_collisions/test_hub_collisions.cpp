#include <unity.h>

#include <cstring>
#include <iterator>
#include <utility>
#include <vector>

#include "../support/script_reader.h"
#include "../support/story_harness.h"
#include "engine/image.h"

using namespace harness;

namespace {

struct Prop {
  const char* name;
  const gen::img::Image& image;
  int x, y;
  engine::Facing approach;
  engine::ImageRect source;
  int base_y = -1, base_h = 0;
};

// Ogni prop disegnato in hub_scenery.cpp, alle stesse coordinate. Tappeto e cavi
// sono piatti e restano calpestabili, quindi non compaiono.
const Prop floor_props[] = {
    {"panca", gen::img::images_hub_bench, 32, 64, engine::Facing::Up},
    {"cuscino", gen::img::images_hub_cushion, 96, 64, engine::Facing::Up},
    {"ciotola", gen::img::images_hub_empty_bowl, 128, 64, engine::Facing::Up},
    {"scrivania", gen::img::images_hub_desk, 304, 48, engine::Facing::Up, {}, 64, 24},
    {"GPU rossa", gen::img::images_hub_gpus, 384, 104, engine::Facing::Left, {0, 0, 32, 16}},
    {"GPU grigia", gen::img::images_hub_gpus, 412, 116, engine::Facing::Up, {32, 0, 32, 16}},
    {"GPU rossa e nera", gen::img::images_hub_gpus, 372, 138, engine::Facing::Up, {0, 16, 32, 16}},
    {"GPU arancione", gen::img::images_hub_gpus, 412, 144, engine::Facing::Up, {32, 16, 32, 16}},
    {"pianta nell'angolo", gen::img::images_hub_plant, 416, 250, engine::Facing::Right, {}, 270, 12},
};

// Appesi o incassati: devono stare interamente sopra muro o mobili solidi.
const Prop wall_props[] = {
    {"porta finale incassata", gen::img::images_hub_final_door, 216, 0, engine::Facing::Up},
    {"porta dell'aula incassata", gen::img::images_hub_aula_door, 160, 0, engine::Facing::Up},
    {"mensola", gen::img::images_hub_shelf, 48, 8, engine::Facing::Up},
    {"applique", gen::img::images_hub_lamp, 32, 24, engine::Facing::Up},
    {"specchio", gen::img::images_hub_mirror, 384, 16, engine::Facing::Up},
    {"monitor sulla scrivania", gen::img::images_hub_terminal, 320, 24, engine::Facing::Up},
    {"tacche sulla parete ovest", gen::img::images_hub_tally, 6, 130, engine::Facing::Left},
};

}  // namespace

void setUp() { input = engine::Input(); fake::set_buttons(0); }
void tearDown() {}

void test_every_solid_looking_floor_prop_blocks_the_actual_player_feet() {
  for (const auto& prop : floor_props) {
    engine::GameState state;
    set(state, "seen_hub_arrival");
    game::StoryRoom room(scenes, state, synth);
    TEST_ASSERT_TRUE(room.start_in("HUB", "start"));
    scenes.start(&room);
    const int w = prop.source.w < 0 ? prop.image.width : prop.source.w;
    const int h = prop.base_h ? prop.base_h : (prop.source.h < 0 ? prop.image.height : prop.source.h);
    const int y0 = prop.base_y < 0 ? prop.y : prop.base_y;
    int x = prop.x + w / 2;
    int y = y0 + h / 2;
    uint8_t button = 0;
    switch (prop.approach) {
      case engine::Facing::Up: y = y0 + h + 12; button = platform::BTN_UP; break;
      case engine::Facing::Down: y = y0 - 12; button = platform::BTN_DOWN; break;
      case engine::Facing::Left: x = prop.x + w + 12; button = platform::BTN_LEFT; break;
      case engine::Facing::Right: x = prop.x - 12; button = platform::BTN_RIGHT; break;
    }
    room.player().place(x, y);
    for (int t = 0; t < 20; ++t) hold(button);
    switch (prop.approach) {
      case engine::Facing::Up:
        TEST_ASSERT_INT_WITHIN_MESSAGE(2, y0 + h + 10, room.player().y(), prop.name); break;
      case engine::Facing::Down:
        TEST_ASSERT_INT_WITHIN_MESSAGE(2, y0, room.player().y(), prop.name); break;
      case engine::Facing::Left:
        TEST_ASSERT_INT_WITHIN_MESSAGE(2, prop.x + w + 10, room.player().x(), prop.name); break;
      case engine::Facing::Right:
        TEST_ASSERT_INT_WITHIN_MESSAGE(2, prop.x - 10, room.player().x(), prop.name); break;
    }
  }
}

void test_every_prop_footprint_has_map_collision() {
  const auto* map = gen::map::find("HUB");
  TEST_ASSERT_NOT_NULL(map);
  for (const auto& list : {std::begin(floor_props), std::begin(wall_props)}) {
    const auto* end = list == std::begin(floor_props) ? std::end(floor_props) : std::end(wall_props);
    for (const auto* it = list; it != end; ++it) {
      const auto& prop = *it;
      const int width = prop.source.w < 0 ? prop.image.width : prop.source.w;
      const int height = prop.base_h ? prop.base_h : (prop.source.h < 0 ? prop.image.height : prop.source.h);
      const int y0 = prop.base_y < 0 ? prop.y : prop.base_y;
      for (int py = 0; py < height; ++py) {
        for (int px = 0; px < width; ++px) {
          TEST_ASSERT_TRUE_MESSAGE(solid_at(*map, prop.x + px, y0 + py), prop.name);
        }
      }
    }
  }
}

void test_procedural_g5_blocks_the_player_at_its_base() {
  engine::GameState state;
  set(state, "seen_hub_arrival");
  game::StoryRoom room(scenes, state, synth);
  TEST_ASSERT_TRUE(room.start_in("HUB", "start"));
  scenes.start(&room);
  for (int y = 80; y < 96; ++y) {
    for (int x = 416; x < 448; ++x) TEST_ASSERT_TRUE(solid_at(*room.room(), x, y));
  }
  room.player().place(432, 108);
  for (int t = 0; t < 20; ++t) hold(platform::BTN_UP);
  TEST_ASSERT_INT_WITHIN(2, 106, room.player().y());
}

// Come la porta della Biblioteca: si entra camminando. Chiusi, il messaggio esce una volta per
// avvicinamento, non a ogni tick passato contro la soglia.
void test_walking_into_a_passage_enters_it_or_says_once_that_it_is_locked() {
  struct Passage { const char* room; int x, y; uint8_t button, back; };
  const Passage passages[] = {
      {"STATION", 424, 200, platform::BTN_RIGHT, platform::BTN_LEFT},
      {"OBSERVER", 240, 270, platform::BTN_DOWN, platform::BTN_UP},
      {"AULA", 176, 88, platform::BTN_UP, platform::BTN_DOWN},
  };
  for (bool unlocked : {false, true}) {
    for (const auto& passage : passages) {
      engine::GameState state;
      for (const char* f : {"seen_hub_arrival", "seen_hub_return_1", "seen_hub_return_2",
                            "seen_observer_threshold", "seen_aula_arrival", "seen_station_arrival",
                            "seen_observer_arrival"}) set(state, f);
      if (unlocked) for (const char* f : {"memory_1", "memory_2", "memory_aula"}) set(state, f);
      game::StoryRoom room(scenes, state, synth);
      TEST_ASSERT_TRUE(room.start_in("HUB", "start"));
      scenes.start(&room);
      room.player().place(passage.x, passage.y);
      if (unlocked) {
        // Le scene già viste sulla strada (il gatto sulla soglia) finiscono subito.
        for (int t = 0; t < 20 && !scenes.transitioning(); ++t) hold(passage.button);
        for (int t = 0; t < 30 && scenes.transitioning(); ++t) tick();
        TEST_ASSERT_EQUAL_STRING_MESSAGE(passage.room, room.room()->name, passage.room);
        continue;
      }
      for (int t = 0; t < 15 && !room.script_running(); ++t) hold(passage.button);
      TEST_ASSERT_TRUE_MESSAGE(room.script_running(), passage.room);
      TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, nullptr, 0));
      for (int t = 0; t < 15; ++t) hold(passage.button);
      TEST_ASSERT_FALSE_MESSAGE(room.script_running(), passage.room);
      TEST_ASSERT_EQUAL_STRING("HUB", room.room()->name);
      for (int t = 0; t < 8; ++t) hold(passage.back);
      for (int t = 0; t < 15 && !room.script_running(); ++t) hold(passage.button);
      TEST_ASSERT_TRUE_MESSAGE(room.script_running(), passage.room);
      TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, nullptr, 0));
      TEST_ASSERT_EQUAL_STRING("HUB", room.room()->name);
    }
  }
}

bool feet_free(const std::vector<bool>& solid, int x, int y) {
  if (x < 10 || y < 10 || x > 470) return false;
  for (int py = y - 10; py < y; ++py) {
    for (int px = x - 10; px < x + 10; ++px) if (solid[py * 480 + px]) return false;
  }
  return true;
}

void test_wall_and_corner_objects_answer_from_floor_reachable_on_foot() {
  const auto* map = gen::map::find("HUB");
  struct Spot { const char* script; int x, y; engine::Facing facing; };
  const Spot spots[] = {
      {"hub_terminal", 336, 108, engine::Facing::Up},
      {"hub_mirror", 400, 76, engine::Facing::Up},
      {"hub_tally", 44, 144, engine::Facing::Left},
      {"hub_plant", 404, 270, engine::Facing::Right},
      {"hub_door", 240, 76, engine::Facing::Up},
      {"hub_passage_aula", 176, 88, engine::Facing::Up},
  };
  // Raggiungibilità a passi di 2 pixel dallo spawn, con la stessa impronta dei piedi.
  std::vector<bool> solid(480 * 320);
  for (int y = 0; y < 320; ++y) {
    for (int x = 0; x < 480; ++x) solid[y * 480 + x] = solid_at(*map, x, y);
  }
  static bool seen[320 / 2][480 / 2];
  std::memset(seen, 0, sizeof(seen));
  std::vector<std::pair<int, int>> queue{{240, 250}};
  seen[125][120] = true;
  for (std::size_t i = 0; i < queue.size(); ++i) {
    const auto [x, y] = queue[i];
    for (const auto& [dx, dy] : {std::pair<int, int>{2, 0}, {-2, 0}, {0, 2}, {0, -2}}) {
      const int nx = x + dx, ny = y + dy;
      if (nx < 0 || ny < 0 || nx >= 480 || ny >= 320 || seen[ny / 2][nx / 2]) continue;
      if (!feet_free(solid, nx, ny)) continue;
      seen[ny / 2][nx / 2] = true;
      queue.push_back({nx, ny});
    }
  }
  for (const auto& spot : spots) {
    TEST_ASSERT_TRUE_MESSAGE(seen[spot.y / 2][spot.x / 2], spot.script);
    engine::GameState state;
    set(state, "seen_hub_arrival");
    game::StoryRoom room(scenes, state, synth);
    TEST_ASSERT_TRUE(room.start_in("HUB", "start"));
    scenes.start(&room);
    room.player().place(spot.x, spot.y);
    room.player().face(spot.facing);
    tick(platform::BTN_A);
    TEST_ASSERT_TRUE_MESSAGE(room.script_running(), spot.script);
    TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, nullptr, 0));
  }
}

void test_west_exit_changes_room_before_tommi_clips_offscreen() {
  engine::GameState state;
  set(state, "seen_hub_arrival");
  game::StoryRoom room(scenes, state, synth);
  TEST_ASSERT_TRUE(room.start_in("HUB", "from_library"));
  scenes.start(&room);
  for (int i = 0; i < 60 && std::strcmp(room.room()->name, "HUB") == 0; ++i) {
    TEST_ASSERT_GREATER_OR_EQUAL(0, room.player().x() - room.player().sheet()->anchor_x);
    hold(platform::BTN_LEFT);
  }
  TEST_ASSERT_EQUAL_STRING("LIBRARY", room.room()->name);
}

void test_removed_window_leaves_no_interaction_on_the_east_wall() {
  engine::GameState state;
  set(state, "seen_hub_arrival");
  game::StoryRoom room(scenes, state, synth);
  TEST_ASSERT_TRUE(room.start_in("HUB", "start"));
  scenes.start(&room);
  for (int i = 0; i < room.room()->object_count; ++i) {
    TEST_ASSERT_NOT_EQUAL(0, std::strcmp("hub_window", room.room()->objects[i].name));
  }
  room.player().place(436, 112);
  room.player().face(engine::Facing::Right);
  tick(platform::BTN_A);
  TEST_ASSERT_FALSE(room.script_running());
  TEST_ASSERT_FALSE(room.dialog().is_open());
}

// Il compressore nell'angolo: da sopra ci si ferma contro il serbatoio, e guardandolo il gatto
// racconta la storia la prima volta, poi una battuta sola.
void test_compressor_blocks_and_answers_from_above() {
  engine::GameState state;
  set(state, "seen_hub_arrival");
  game::StoryRoom room(scenes, state, synth);
  TEST_ASSERT_TRUE(room.start_in("HUB", "start"));
  scenes.start(&room);
  room.player().place(80, 236);
  for (int t = 0; t < 20; ++t) hold(platform::BTN_DOWN);
  TEST_ASSERT_INT_WITHIN(2, 256, room.player().y());
  TEST_ASSERT_EQUAL(80, room.player().x());
  tick(platform::BTN_A);
  TEST_ASSERT_TRUE(room.script_running());
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, nullptr, 0));
  TEST_ASSERT_EQUAL(1, flag(state, "ex_hub_compressor"));
  Reader again(state, "hub_compressor");
  TEST_ASSERT_EQUAL(1, again.lines.size());
  TEST_ASSERT_TRUE(again.said("Non accenderlo."));
}

// Nella soglia della porta dell'aula Tommi passa sotto cartello e architrave, non sopra.
void test_aula_doorway_keeps_sign_and_lintel_in_front_of_tommi() {
  engine::GameState state;
  for (const char* f : {"seen_hub_arrival", "memory_1", "memory_2"}) set(state, f);
  game::StoryRoom room(scenes, state, synth);
  TEST_ASSERT_TRUE(room.start_in("HUB", "start"));
  scenes.start(&room);
  room.player().place(240, 200);
  tick();
  const auto away = capture(room);
  room.player().place(176, 70);
  const auto inside = capture(room);
  int differ = 0;
  // Il cartello (righe 2-10) e l'architrave (13-15) sono opachi; tra i due si vede il muro.
  for (int y = 2; y < 16; ++y) {
    if (y == 11 || y == 12) continue;
    const int left = y < 11 ? 164 : 160, right = y < 11 ? 187 : 192;
    for (int x = left; x < right; ++x) TEST_ASSERT_EQUAL_HEX16(away[y * 480 + x], inside[y * 480 + x]);
  }
  for (int y = 16; y < 62; ++y) {
    for (int x : {160, 161, 162, 189, 190, 191}) TEST_ASSERT_EQUAL_HEX16(away[y * 480 + x], inside[y * 480 + x]);
    for (int x = 163; x < 189; ++x) differ += away[y * 480 + x] != inside[y * 480 + x];
  }
  TEST_ASSERT_GREATER_THAN(200, differ);  // Tommi c'è, dentro la soglia
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_procedural_g5_blocks_the_player_at_its_base);
  RUN_TEST(test_every_solid_looking_floor_prop_blocks_the_actual_player_feet);
  RUN_TEST(test_every_prop_footprint_has_map_collision);
  RUN_TEST(test_walking_into_a_passage_enters_it_or_says_once_that_it_is_locked);
  RUN_TEST(test_wall_and_corner_objects_answer_from_floor_reachable_on_foot);
  RUN_TEST(test_west_exit_changes_room_before_tommi_clips_offscreen);
  RUN_TEST(test_removed_window_leaves_no_interaction_on_the_east_wall);
  RUN_TEST(test_compressor_blocks_and_answers_from_above);
  RUN_TEST(test_aula_doorway_keeps_sign_and_lintel_in_front_of_tommi);
  return UNITY_END();
}
