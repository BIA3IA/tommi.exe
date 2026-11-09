#include <unity.h>

#include <cstring>
#include <utility>
#include <vector>

#include "../support/story_harness.h"
#include "engine/font.h"
#include "game/observer_effects.h"

using namespace harness;

namespace {

struct Rect {
  const char* what;
  int x, y, w, h;
};

// Tutto ciò che observer_effects disegna sopra il pavimento, con l'ingombro in pixel.
const Rect kProps[] = {
    {"schermo dell'occhio", 160, 6, 160, 78},   {"monitor a ovest", 32, 26, 96, 38},
    {"monitor del pirata", 352, 26, 32, 38},    {"monitor della console", 184, 90, 104, 38},
    {"scrivania", 176, 116, 128, 32},           {"condotto verso l'occhio", 161, 84, 4, 62},
    {"base della sedia", 216, 180, 48, 16},                {"cestino di mele", 64, 256, 32, 32},
    {"rack DIN", 0, 32, 32, 80},               {"rack FARORE", 448, 32, 32, 80},
    {"rack NAYRU", 0, 208, 32, 80},
    {"terminale del registro", 448, 152, 32, 48}, {"cavi e targhetta", 4, 64, 28, 124},
    {"cavo del terminale", 452, 112, 6, 42},
};

// Decalcomanie a pavimento: ci si cammina sopra per scelta.
const Rect kDecals[] = {
    {"griglia dei tubi", 32, 128, 128, 128},
    {"striscia viola a ovest", 32, 280, 32, 4},
    {"striscia viola a est", 96, 280, 32, 4},
};

struct Spot {
  const char* script;
  int x, y;
  engine::Facing facing;
};

const Spot kSpots[] = {
    {"observer_eye", 150, 84, engine::Facing::Right},     {"observer_eye", 330, 84, engine::Facing::Left},
    {"observer_monitors", 190, 172, engine::Facing::Up},  {"observer_monitors", 280, 172, engine::Facing::Up},
    {"observer_monitors", 150, 120, engine::Facing::Right},
    {"observer_static", 80, 88, engine::Facing::Up},      {"observer_pirate", 368, 88, engine::Facing::Up},
    {"observer_cables", 48, 170, engine::Facing::Left},   {"observer_log_terminal", 430, 182, engine::Facing::Right},
    {"observer_npc", 336, 150, engine::Facing::Up},       {"observer_bia", 296, 214, engine::Facing::Up},
    {"cat_interact_observer", 436, 130, engine::Facing::Up}, {"observer_apples", 80, 244, engine::Facing::Down},
    {"observer_nayru", 48, 250, engine::Facing::Left},    {"observer_pipe_1_1", 80, 214, engine::Facing::Up},
    {"observer_pipe_3_3", 176, 240, engine::Facing::Left},
};

class Probe : public game::StoryRoom {
 public:
  using StoryRoom::StoryRoom;
  const char* last = nullptr;

 protected:
  void on_script(const char* script) override {
    last = script;
    StoryRoom::on_script(script);
  }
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

const gen::map::Room& observer_map() {
  const auto* map = gen::map::find("OBSERVER");
  TEST_ASSERT_NOT_NULL(map);
  return *map;
}

bool solid_at(const gen::map::Room& map, int x, int y) {
  if (map.solid[(y / 32) * gen::map::kWidth + x / 32]) return true;
  for (int i = 0; i < map.object_count; ++i) {
    const auto& o = map.objects[i];
    if (o.kind == gen::map::Kind::Wall && x >= o.x && x < o.x + o.w && y >= o.y && y < o.y + o.h) return true;
  }
  return false;
}

// Stesso ingombro dei piedi di RoomScene (20×10 sopra il punto), NPC fermi compresi.
bool feet_free(const gen::map::Room& map, int x, int y) {
  const int x0 = x - 10, x1 = x + 10, y0 = y - 10;
  if (x0 < 0 || y0 < 0 || x1 > 480 || y > 320) return false;
  for (int py = y0; py < y; ++py) {
    for (int px = x0; px < x1; ++px) if (solid_at(map, px, py)) return false;
  }
  for (int i = 0; i < map.object_count; ++i) {
    const auto& o = map.objects[i];
    if (o.kind != gen::map::Kind::Npc) continue;
    if (x0 < o.x + 14 && o.x - 14 < x1 && y0 < o.y && o.y - 12 < y) return false;
  }
  return true;
}

void enter(game::StoryRoom& room) {
  TEST_ASSERT_TRUE(room.start_in("OBSERVER", "from_hub"));
  scenes.start(&room);
}

}  // namespace

void setUp() { input = engine::Input(); fake::set_buttons(0); }
void tearDown() {}

void test_every_drawn_prop_rests_on_solid_ground() {
  const auto& map = observer_map();
  for (const Rect& p : kProps) {
    for (int y = p.y; y < p.y + p.h; ++y) {
      for (int x = p.x; x < p.x + p.w; ++x) {
        char message[96];
        std::snprintf(message, sizeof(message), "%s calpestabile in (%d,%d)", p.what, x, y);
        if (!solid_at(map, x, y)) TEST_FAIL_MESSAGE(message);
      }
    }
  }
  for (const Rect& d : kDecals) {
    for (int y = d.y; y < d.y + d.h; ++y) {
      for (int x = d.x; x < d.x + d.w; ++x) TEST_ASSERT_FALSE_MESSAGE(solid_at(map, x, y), d.what);
    }
  }
}

void test_pushing_against_props_never_climbs_on_them() {
  struct Push {
    const char* what;
    int x, y;
    uint8_t button;
    int stop;  // coordinata dei piedi sull'asse del movimento
  };
  const Push pushes[] = {
      {"mele dall'alto", 80, 236, platform::BTN_DOWN, 256},
      {"mele da destra", 116, 270, platform::BTN_LEFT, 106},
      {"scrivania a sinistra", 190, 190, platform::BTN_UP, 170},
      {"scrivania a destra", 290, 190, platform::BTN_UP, 170},
      {"scrivania di lato", 140, 120, platform::BTN_RIGHT, 150},
      {"sedia", 240, 220, platform::BTN_UP, 206},
      {"schermo dal lato ovest", 140, 84, platform::BTN_RIGHT, 150},
      {"schermo dal lato est", 340, 84, platform::BTN_LEFT, 330},
      {"monitor a ovest", 80, 100, platform::BTN_UP, 74},
      {"monitor del pirata", 368, 100, platform::BTN_UP, 74},
      {"rack DIN", 60, 100, platform::BTN_LEFT, 42},
      {"rack NAYRU", 60, 250, platform::BTN_LEFT, 42},
      {"rack FARORE", 420, 80, platform::BTN_RIGHT, 438},
      {"terminale", 420, 182, platform::BTN_RIGHT, 438},
      {"cavi", 60, 170, platform::BTN_LEFT, 42},
  };
  for (const Push& p : pushes) {
    engine::GameState state;
    set(state, "seen_observer_arrival");
    game::StoryRoom room(scenes, state, synth);
    enter(room);
    room.player().place(p.x, p.y);
    for (int t = 0; t < 30; ++t) hold(p.button);
    hold(0);
    const bool vertical = p.button == platform::BTN_UP || p.button == platform::BTN_DOWN;
    TEST_ASSERT_INT_WITHIN_MESSAGE(2, p.stop, vertical ? room.player().y() : room.player().x(), p.what);
  }
}

void test_spawn_and_characters_stand_on_free_floor() {
  const auto& map = observer_map();
  for (int i = 0; i < map.object_count; ++i) {
    const auto& o = map.objects[i];
    if (o.kind == gen::map::Kind::Npc) {
      for (int y = o.y - 12; y < o.y; ++y) {
        for (int x = o.x - 14; x < o.x + 14; ++x) TEST_ASSERT_FALSE_MESSAGE(solid_at(map, x, y), o.name);
      }
    }
  }
  engine::GameState state;
  set(state, "seen_observer_arrival");
  game::StoryRoom room(scenes, state, synth);
  enter(room);
  TEST_ASSERT_TRUE(feet_free(map, room.player().x(), room.player().y()));
}

void test_every_interaction_is_reached_on_foot_and_runs_its_own_script() {
  const auto& map = observer_map();
  static bool visited[320][480];
  std::memset(visited, 0, sizeof(visited));
  std::vector<std::pair<int, int>> queue = {{400, 100}};  // from_hub
  TEST_ASSERT_TRUE(feet_free(map, 400, 100));
  visited[100][400] = true;
  for (std::size_t head = 0; head < queue.size(); ++head) {
    const auto [cx, cy] = queue[head];
    for (const auto [dx, dy] : {std::pair<int, int>{-1, 0}, {1, 0}, {0, -1}, {0, 1}}) {
      const int nx = cx + dx, ny = cy + dy;
      if (nx < 0 || nx >= 480 || ny < 0 || ny >= 320 || visited[ny][nx] || !feet_free(map, nx, ny)) continue;
      visited[ny][nx] = true;
      queue.emplace_back(nx, ny);
    }
  }
  for (const Spot& s : kSpots) {
    char message[96];
    std::snprintf(message, sizeof(message), "%s: (%d,%d) non si raggiunge a piedi", s.script, s.x, s.y);
    TEST_ASSERT_TRUE_MESSAGE(visited[s.y][s.x], message);

    engine::GameState state;
    set(state, "seen_observer_arrival");
    Probe room(scenes, state, synth);
    enter(room);
    room.player().place(s.x, s.y);
    room.player().face(s.facing);
    tick(platform::BTN_A);
    TEST_ASSERT_NOT_NULL_MESSAGE(room.last, s.script);
    TEST_ASSERT_EQUAL_STRING_MESSAGE(s.script, room.last, message);
  }
}

void test_bia_stands_beside_the_empty_chair() {
  engine::GameState state;
  set(state, "seen_observer_arrival");
  game::StoryRoom room(scenes, state, synth);
  enter(room);
  const engine::Actor* bia = room.find_actor("bia");
  TEST_ASSERT_NOT_NULL(bia);
  // Non c'è uno sprite seduto: il suo fotogramma intero sta a destra della sedia (x 216..264).
  const auto& sprite = gen::img::sprites_bia;
  TEST_ASSERT_GREATER_OR_EQUAL(264, bia->x() - sprite.anchor_x);
  TEST_ASSERT_GREATER_THAN(148, bia->y());
  snapshot(room, "observer_bia_beside_chair");
}

void test_leaving_north_changes_room_before_tommi_leaves_the_screen() {
  engine::GameState state;
  set(state, "seen_observer_arrival");
  game::StoryRoom room(scenes, state, synth);
  enter(room);
  int frames = 0;
  for (int t = 0; t < 60 && std::strcmp(room.room()->name, "OBSERVER") == 0; ++t) {
    TEST_ASSERT_GREATER_OR_EQUAL_MESSAGE(0, room.player().y() - gen::img::sprites_tommi.anchor_y,
                                         "la testa di Tommi esce dallo schermo");
    if (room.player().y() < 80 && frames++ == 0) snapshot(room, "observer_door_threshold");
    hold(platform::BTN_UP);
  }
  hold(0);
  TEST_ASSERT_EQUAL_STRING("HUB", room.room()->name);
}

void test_rack_names_fit_inside_their_plates() {
  game::ObserverEffects effects;
  effects.reset(false, false);
  std::vector<uint16_t> pixels(engine::Canvas::kWidth * engine::Canvas::kHeight);
  LGFX_Sprite band;
  band.setColorDepth(16);
  band.createSprite(engine::Canvas::kWidth, 32);
  for (int top = 0; top < engine::Canvas::kHeight; top += 32) {
    engine::Canvas canvas(band, top);
    canvas.fill(0);
    effects.draw_background(canvas);
    std::memcpy(pixels.data() + top * engine::Canvas::kWidth, band.getBuffer(),
                engine::Canvas::kWidth * 32 * sizeof(uint16_t));
  }
  // NAYRU ronza in azzurro mana (0x4E7F, byte scambiati nel buffer): tutte le lettere sopra il rack.
  const uint16_t mana = 0x7F4E;
  int ink = 0;
  for (int y = 200; y < 220; ++y) {
    for (int x = 0; x < 32; ++x) {
      if (pixels[y * engine::Canvas::kWidth + x] != mana) continue;
      TEST_ASSERT_TRUE_MESSAGE(x >= 1 && x <= 30, "NAYRU esce dalla targhetta");
      ++ink;
    }
  }
  TEST_ASSERT_GREATER_THAN(20, ink);
  // Il nome completo FARORE resta sulla targhetta, senza tagliare le lettere al bordo destro.
  for (int y = 28; y < 40; ++y) {
    for (int x = 440; x < 448; ++x) {
      TEST_ASSERT_NOT_EQUAL_MESSAGE(0x6C52, pixels[y * engine::Canvas::kWidth + x],
                                    "FARORE esce dalla targhetta");
    }
  }
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_every_drawn_prop_rests_on_solid_ground);
  RUN_TEST(test_pushing_against_props_never_climbs_on_them);
  RUN_TEST(test_spawn_and_characters_stand_on_free_floor);
  RUN_TEST(test_every_interaction_is_reached_on_foot_and_runs_its_own_script);
  RUN_TEST(test_bia_stands_beside_the_empty_chair);
  RUN_TEST(test_leaving_north_changes_room_before_tommi_leaves_the_screen);
  RUN_TEST(test_rack_names_fit_inside_their_plates);
  return UNITY_END();
}
