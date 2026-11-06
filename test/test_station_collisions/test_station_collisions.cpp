#include <unity.h>

#include <utility>
#include <vector>

#include "../support/story_harness.h"
#include "game/station_effects.h"

using namespace harness;

namespace {

struct Prop { const char* name; int x, y, w, h; engine::Facing approach; };
const Prop kProps[] = {
    {"panchina", 32, 96, 32, 64, engine::Facing::Left},
    {"oggetti smarriti", 32, 204, 64, 52, engine::Facing::Left},
    {"tavolino", 224, 224, 32, 32, engine::Facing::Up},
    {"meteo", 384, 96, 64, 32, engine::Facing::Right},
    {"biglietteria", 384, 128, 64, 32, engine::Facing::Right},
    {"snack", 384, 160, 64, 32, engine::Facing::Right},
    // La tenda a righe parte da y 184: da sopra ci si ferma prima, mai sul tetto del banco.
    {"bancarella", 320, 176, 96, 74, engine::Facing::Right},
    {"bancarella da sopra", 320, 176, 96, 74, engine::Facing::Down},
    {"cartellone", 128, 136, 80, 48, engine::Facing::Left},
    // Pali, poster, orario e orologi stanno sulla stessa fila: dietro non si passa, sennò Tommi
    // finisce in piedi sopra gli orologi davanti ai tabelloni.
    {"palo della pensilina 1", 42, 64, 12, 32, engine::Facing::Up},
    {"palo col poster", 164, 64, 24, 32, engine::Facing::Up},
    {"palo con l'orario", 292, 64, 24, 32, engine::Facing::Up},
    {"palo della pensilina 4", 426, 64, 12, 32, engine::Facing::Up},
    {"orologio sinistro", 96, 64, 32, 32, engine::Facing::Up},
    {"orologio di mezzo", 224, 64, 32, 32, engine::Facing::Up},
    {"orologio destro", 352, 64, 32, 32, engine::Facing::Up},
    {"tra un orologio e il palo", 54, 64, 42, 32, engine::Facing::Up},
    {"sotto il tabellone di destra", 384, 64, 42, 32, engine::Facing::Up},
};

void set(engine::GameState& state, const char* name) {
  for (std::size_t i = 0; i < gen::story::kFlagCount; ++i) {
    if (std::strcmp(gen::story::kFlagNames[i].name, name) == 0) {
      state.flags[gen::story::kFlagNames[i].id] = true;
      return;
    }
  }
  TEST_FAIL_MESSAGE(name);
}

void hold(uint8_t buttons) {
  fake::set_buttons(buttons);
  for (int ms = 0; ms < 33; ++ms) input.poll(++now);
  input.update();
  scenes.update(input);
}

bool solid_at(const gen::map::Room& room, int x, int y) {
  if (room.solid[(y / 32) * 15 + x / 32]) return true;
  for (int i = 0; i < room.object_count; ++i) {
    const auto& o = room.objects[i];
    if (o.kind == gen::map::Kind::Wall && x >= o.x && x < o.x + o.w && y >= o.y && y < o.y + o.h) return true;
  }
  return false;
}

}  // namespace

void setUp() { input = engine::Input(); fake::set_buttons(0); }
void tearDown() {}

void test_station_prop_footprints_are_solid_but_water_and_bias_standing_spot_are_floor() {
  const auto* room = gen::map::find("STATION");
  TEST_ASSERT_NOT_NULL(room);
  for (const auto& p : kProps) {
    for (int y = p.y; y < p.y + p.h; ++y) {
      for (int x = p.x; x < p.x + p.w; ++x) TEST_ASSERT_TRUE_MESSAGE(solid_at(*room, x, y), p.name);
    }
  }
  TEST_ASSERT_FALSE(solid_at(*room, 80, 272));  // pozzanghera piatta
  TEST_ASSERT_FALSE(solid_at(*room, 334, 280)); // Bia in piedi davanti al banco
  TEST_ASSERT_FALSE(solid_at(*room, 334, 255));
  // Il riflesso dell'orologio è acqua: ci si cammina sopra.
  TEST_ASSERT_FALSE(solid_at(*room, game::StationEffects::kPuddleX, game::StationEffects::kPuddleY));
  // Oltre la linea gialla non si va.
  for (int x = 0; x < 480; x += 16) TEST_ASSERT_TRUE(solid_at(*room, x, 63));
}

void test_walking_cannot_climb_on_station_furniture() {
  for (const auto& p : kProps) {
    engine::GameState state;
    set(state, "seen_station_arrival");
    game::StoryRoom room(scenes, state, synth);
    TEST_ASSERT_TRUE(room.start_in("STATION", "from_hub"));
    scenes.start(&room);
    int x = p.x + p.w / 2, y = p.y + p.h / 2;
    uint8_t button;
    if (p.approach == engine::Facing::Up) { y = p.y + p.h + 12; button = platform::BTN_UP; }
    else if (p.approach == engine::Facing::Down) { y = p.y - 12; button = platform::BTN_DOWN; }
    else if (p.approach == engine::Facing::Left) { x = p.x + p.w + 12; button = platform::BTN_LEFT; }
    else { x = p.x - 12; button = platform::BTN_RIGHT; }
    room.player().place(x, y);
    for (int i = 0; i < 20; ++i) hold(button);
    if (p.approach == engine::Facing::Up) TEST_ASSERT_INT_WITHIN_MESSAGE(2, p.y + p.h + 10, room.player().y(), p.name);
    else if (p.approach == engine::Facing::Down) TEST_ASSERT_INT_WITHIN_MESSAGE(2, p.y, room.player().y(), p.name);
    else if (p.approach == engine::Facing::Left) TEST_ASSERT_INT_WITHIN_MESSAGE(2, p.x + p.w + 10, room.player().x(), p.name);
    else TEST_ASSERT_INT_WITHIN_MESSAGE(2, p.x - 10, room.player().x(), p.name);
  }
}

void test_every_station_interaction_has_a_floor_route_from_the_entrance() {
  const auto* room = gen::map::find("STATION");
  TEST_ASSERT_NOT_NULL(room);
  bool visited[40][60] = {};
  auto free_feet = [&](int x, int y) {
    if (x < 10 || x + 10 > 480 || y < 10 || y > 320) return false;
    for (int py = y - 10; py < y; ++py) {
      for (int px = x - 10; px < x + 10; ++px) if (solid_at(*room, px, py)) return false;
    }
    return true;
  };
  std::vector<std::pair<int, int>> queue = {{7, 25}};  // from_hub: (56,200)
  visited[25][7] = true;
  for (std::size_t head = 0; head < queue.size(); ++head) {
    const auto [cx, cy] = queue[head];
    for (const auto [dx, dy] : {std::pair<int, int>{-1, 0}, {1, 0}, {0, -1}, {0, 1}}) {
      const int nx = cx + dx, ny = cy + dy;
      if (nx < 0 || nx >= 60 || ny < 0 || ny >= 40 || visited[ny][nx] || !free_feet(nx * 8, ny * 8)) continue;
      visited[ny][nx] = true;
      queue.emplace_back(nx, ny);
    }
  }
  const std::pair<int, int> targets[] = {
      {80, 112}, {208, 112}, {336, 112}, {304, 112}, {112, 112}, {240, 112}, {368, 112},
      {80, 128}, {112, 240}, {112, 280}, {240, 216}, {368, 144}, {368, 176},
      {300, 224}, {310, 280}, {400, 270},
  };
  for (const auto [x, y] : targets) {
    char message[80];
    std::snprintf(message, sizeof(message), "nessun percorso verso (%d,%d)", x, y);
    TEST_ASSERT_TRUE_MESSAGE(visited[y / 8][x / 8], message);
  }
}

void test_west_exit_changes_room_before_tommi_crosses_the_screen_edge() {
  engine::GameState state;
  set(state, "seen_station_arrival");
  set(state, "seen_hub_arrival");
  game::StoryRoom room(scenes, state, synth);
  room.start_in("STATION", "from_hub");
  scenes.start(&room);
  for (int i = 0; i < 120 && std::strcmp(room.room()->name, "STATION") == 0; ++i) {
    hold(platform::BTN_LEFT);
    if (std::strcmp(room.room()->name, "STATION") == 0) {
      TEST_ASSERT_GREATER_OR_EQUAL(0, room.player().x() - gen::img::sprites_tommi.anchor_x);
    }
  }
  TEST_ASSERT_EQUAL_STRING("HUB", room.room()->name);
  TEST_ASSERT_EQUAL(0, flag(state, "seen_station_exit"));
}

void test_market_stall_and_bia_are_separate_reachable_targets() {
  engine::GameState state;
  set(state, "seen_station_arrival");
  game::StoryRoom room(scenes, state, synth);
  room.start_in("STATION", "from_hub");
  scenes.start(&room);
  engine::Actor* bia = room.find_actor("bia");
  TEST_ASSERT_NOT_NULL(bia);
  TEST_ASSERT_EQUAL(334, bia->x());
  TEST_ASSERT_EQUAL(280, bia->y());
  room.player().place(300, 224);
  room.player().face(engine::Facing::Right);
  tick(platform::BTN_A);
  TEST_ASSERT_TRUE(room.script_running());
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, nullptr, 0));
  TEST_ASSERT_EQUAL(0, flag(state, "bia_met_station"));
  room.player().place(310, 280);
  room.player().face(engine::Facing::Right);
  tick(platform::BTN_A);
  TEST_ASSERT_TRUE(room.script_running());
  const int bye = 2;
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, &bye, 1));
  TEST_ASSERT_EQUAL(1, flag(state, "bia_met_station"));
  snapshot(room, "station_redesign_room");
}

void test_polinetwork_billboard_is_read_from_below() {
  engine::GameState state;
  set(state, "seen_station_arrival");
  game::StoryRoom room(scenes, state, synth);
  room.start_in("STATION", "from_hub");
  scenes.start(&room);
  room.player().place(168, 200);
  room.player().face(engine::Facing::Up);
  tick(platform::BTN_A);
  TEST_ASSERT_TRUE(room.script_running());
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, nullptr, 0));
}

// Tommi spinto contro la tenda da sopra e verso l'orologio e il tabellone di destra: le foto servono a
// controllare a occhio che resti davanti (o accanto) e mai sopra.
void test_tommi_pressed_against_stall_and_clock() {
  engine::GameState state;
  set(state, "seen_station_arrival");
  game::StoryRoom room(scenes, state, synth);
  room.start_in("STATION", "from_hub");
  scenes.start(&room);
  room.player().place(352, 150);
  for (int i = 0; i < 30; ++i) hold(platform::BTN_DOWN);
  hold(0);
  TEST_ASSERT_LESS_OR_EQUAL(176, room.player().y());
  snapshot(room, "station_stall_from_above");
  room.player().place(340, 160);
  for (int i = 0; i < 30; ++i) hold(platform::BTN_UP);
  hold(0);
  TEST_ASSERT_GREATER_OR_EQUAL(106, room.player().y());
  snapshot(room, "station_under_the_right_board");
  room.player().place(368, 140);
  for (int i = 0; i < 30; ++i) hold(platform::BTN_UP);
  hold(0);
  snapshot(room, "station_clock_from_below");
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_station_prop_footprints_are_solid_but_water_and_bias_standing_spot_are_floor);
  RUN_TEST(test_walking_cannot_climb_on_station_furniture);
  RUN_TEST(test_every_station_interaction_has_a_floor_route_from_the_entrance);
  RUN_TEST(test_west_exit_changes_room_before_tommi_crosses_the_screen_edge);
  RUN_TEST(test_market_stall_and_bia_are_separate_reachable_targets);
  RUN_TEST(test_polinetwork_billboard_is_read_from_below);
  RUN_TEST(test_tommi_pressed_against_stall_and_clock);
  return UNITY_END();
}
