#include <unity.h>

#include <cstdio>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include "engine/room_scene.h"
#include "platform/fake/fake_control.h"

namespace fake = platform::fake;

namespace {

using engine::Facing;
using gen::map::Kind;

engine::SceneManager scenes;
engine::Input input;
uint32_t now = 0;

constexpr int kW = 480, kH = 320;
constexpr int kHeadroom = 20;

class ProbeRoom : public engine::RoomScene {
 public:
  ProbeRoom() : RoomScene(scenes, gen::img::sprites_tommi) {}
  const char* on_flag = "";
  const char* last_script = nullptr;

 protected:
  // Le scene d'arrivo sono già viste: il loro trigger non deve rispondere al posto dell'oggetto.
  bool condition(const char* flag) const override {
    return std::strcmp(flag, on_flag) == 0 || std::strncmp(flag, "seen_", 5) == 0;
  }
    // Solo il primo: un trigger sotto i piedi scatterebbe subito dopo, nello stesso tick.
  void on_script(const char* script) override {
    if (!last_script) last_script = script;
  }
};

void tick(uint8_t buttons = 0) {
  fake::set_buttons(buttons);
  for (int ms = 0; ms < 33; ++ms) input.poll(++now);
  fake::set_buttons(0);
  for (int ms = 0; ms < 10; ++ms) input.poll(++now);
  input.update();
  scenes.update(input);
}

bool inside(const gen::map::Object& o, int x, int y) {
  return x >= o.x && x < o.x + o.w && y >= o.y && y < o.y + o.h;
}

// Muri, mobili e piedi degli NPC: dove Tommi non può mettere i piedi.
std::vector<bool> solid_of(const gen::map::Room* room) {
  std::vector<bool> solid(kW * kH);
  for (int y = 0; y < kH; ++y) {
    for (int x = 0; x < kW; ++x) {
      bool s = room->solid[y / 32 * 15 + x / 32];
      for (int i = 0; i < room->object_count && !s; ++i) {
        const auto& o = room->objects[i];
        if (o.kind == Kind::Wall && inside(o, x, y)) s = true;
        if (o.kind == Kind::Npc && x >= o.x - 14 && x < o.x + 14 && y >= o.y - 12 && y < o.y) s = true;
      }
      solid[y * kW + x] = s;
    }
  }
  return solid;
}

bool feet_free(const std::vector<bool>& solid, int x, int y) {
  if (x < 10 || y < 10 || x > kW - 10 || y > kH) return false;
  for (int py = y - 10; py < y; ++py) {
    for (int px = x - 10; px < x + 10; ++px) {
      if (solid[py * kW + px]) return false;
    }
  }
  return true;
}

// Dove si arriva a piedi dallo spawn, a passi di un pixel.
std::vector<bool> reachable(const std::vector<bool>& solid, int x0, int y0) {
  std::vector<bool> seen(kW * (kH + 1));
  std::vector<std::pair<int, int>> queue{{x0, y0}};
  seen[y0 * kW + x0] = true;
  for (std::size_t i = 0; i < queue.size(); ++i) {
    const auto [x, y] = queue[i];
    for (const auto& [dx, dy] : {std::pair<int, int>{1, 0}, {-1, 0}, {0, 1}, {0, -1}}) {
      const int nx = x + dx, ny = y + dy;
      if (nx < 0 || ny < 0 || nx >= kW || ny > kH || seen[ny * kW + nx] || !feet_free(solid, nx, ny)) continue;
      seen[ny * kW + nx] = true;
      queue.push_back({nx, ny});
    }
  }
  return seen;
}

struct Spot {
  int x, y;
  Facing facing;
};

// Punti calpestabili a non più di 4 px da un lato, con i piedi soprattutto davanti all'oggetto.
// Dentro un'uscita Tommi cambierebbe stanza prima di poter premere A: quei punti non contano.
std::vector<Spot> spots_beside(const gen::map::Room* room, int ox, int oy, int ow, int oh, const std::vector<bool>& reach,
                               int max_gap = 4) {
  std::vector<Spot> out;
  const auto ok = [&](int x, int y) {
    if (x < 0 || y < 0 || x >= kW || y > kH || !reach[y * kW + x]) return false;
    for (int i = 0; i < room->object_count; ++i) {
      if (room->objects[i].kind == Kind::Exit && inside(room->objects[i], x, y - 1)) return false;
    }
    return true;
  };
  for (int gap = 0; gap <= max_gap; ++gap) {
    for (int x = ox; x < ox + ow; ++x) {
      if (ok(x, oy + oh + 10 + gap)) out.push_back({x, oy + oh + 10 + gap, Facing::Up});
      if (ok(x, oy - gap)) out.push_back({x, oy - gap, Facing::Down});
    }
    for (int y = oy + 6; y < oy + oh + 5; ++y) {
      if (ok(ox - 10 - gap, y)) out.push_back({ox - 10 - gap, y, Facing::Right});
      if (ok(ox + ow + 10 + gap, y)) out.push_back({ox + ow + 10 + gap, y, Facing::Left});
    }
  }
  return out;
}

struct Map {
  const gen::map::Room* room;
  const gen::map::Object* spawn;
  std::vector<bool> reach;
};

Map load_map(const char* name) {
  Map m{gen::map::find(name), nullptr, {}};
  TEST_ASSERT_NOT_NULL_MESSAGE(m.room, name);
  for (int i = 0; i < m.room->object_count && !m.spawn; ++i) {
    if (m.room->objects[i].kind == Kind::Spawn) m.spawn = &m.room->objects[i];
  }
  m.reach = reachable(solid_of(m.room), m.spawn->x, m.spawn->y);
  return m;
}

const char* press_a(const Map& m, const gen::map::Object& o, const Spot& s) {
  static ProbeRoom room;
  room.on_flag = o.condition && o.condition[0] != '!' ? o.condition : "";
  TEST_ASSERT_TRUE(room.start_in(m.room->name, m.spawn->name));
  scenes.start(&room);
  room.player().place(s.x, s.y);
  room.player().face(s.facing);
  room.last_script = nullptr;
  tick(platform::BTN_A);
  return room.last_script;
}

// Un personaggio lì davanti, o un oggetto più piccolo appoggiato sopra a questo (l'orologio sul
// cartello), è la cosa più vicina: risponde lui.
bool in_front(const gen::map::Room* room, const gen::map::Object& target, const char* script) {
  for (int i = 0; i < room->object_count; ++i) {
    const auto& o = room->objects[i];
    if (!o.script || std::strcmp(o.script, script) != 0) continue;
    if (o.kind == Kind::Npc) return true;
    if (o.kind == Kind::Interact && o.x < target.x + target.w && target.x < o.x + o.w && o.y < target.y + target.h &&
        target.y < o.y + o.h) return true;
  }
  return false;
}

constexpr const char* kRooms[] = {"HUB", "LIBRARY", "STATION", "AULA", "OBSERVER"};

const char* side_name(Facing f) {
  switch (f) {
    case Facing::Up: return "da sotto";
    case Facing::Down: return "da sopra";
    case Facing::Left: return "da destra";
    case Facing::Right: return "da sinistra";
  }
  return "?";
}

}  // namespace

void setUp() { input = engine::Input(); }
void tearDown() {}

// Di lato, da sotto e da sopra: basta stargli accanto e guardarlo. Un personaggio fermo lì davanti
// conta come l'oggetto più vicino.
void test_every_object_answers_from_every_free_side_while_facing_it() {
  std::string failures;
  for (const char* name : kRooms) {
    const Map m = load_map(name);
    for (int i = 0; i < m.room->object_count; ++i) {
      const auto& o = m.room->objects[i];
      if (o.kind != Kind::Interact) continue;
      for (const Spot& s : spots_beside(m.room, o.x, o.y, o.w, o.h, m.reach)) {
        const char* got = press_a(m, o, s);
        if (got && (std::strcmp(got, o.script) == 0 || in_front(m.room, o, got))) continue;
        char line[160];
        std::snprintf(line, sizeof(line), "%s %s %s (%d,%d) -> %s\n", name, o.name, side_name(s.facing), s.x, s.y,
                      got ? got : "niente");
        failures += line;
      }
    }
  }
  if (!failures.empty()) std::printf("%s", failures.c_str());
  TEST_ASSERT_TRUE_MESSAGE(failures.empty(), "oggetti che non rispondono di lato");
}

// Camminando contro un personaggio ci si ferma a contatto con i suoi piedi: da lì deve rispondere,
// anche arrivando da sopra.
void test_characters_answer_when_touched_from_any_side() {
  std::string failures;
  for (const char* name : kRooms) {
    const Map m = load_map(name);
    for (int i = 0; i < m.room->object_count; ++i) {
      const auto& o = m.room->objects[i];
      if (o.kind != Kind::Npc) continue;
      bool sides[4] = {};
      for (const Spot& s : spots_beside(m.room, o.x - 14, o.y - 12, 28, 12, m.reach, 0)) {
        const int side = static_cast<int>(s.facing);
        if (sides[side]) continue;
        sides[side] = true;
        const char* got = press_a(m, o, s);
        if (got && std::strcmp(got, o.script) == 0) continue;
        char line[160];
        std::snprintf(line, sizeof(line), "%s %s %s (%d,%d) -> %s\n", name, o.name, side_name(s.facing), s.x, s.y,
                      got ? got : "niente");
        failures += line;
      }
    }
  }
  if (!failures.empty()) std::printf("%s", failures.c_str());
  TEST_ASSERT_TRUE_MESSAGE(failures.empty(), "personaggi che non rispondono a contatto");
}

// La mano arriva poco oltre i piedi: a un passo e mezzo di distanza non succede niente.
void test_reach_stops_short_of_things_further_away() {
  const Map m = load_map("HUB");
  const gen::map::Object* cat = nullptr;
  for (int i = 0; i < m.room->object_count; ++i) {
    const auto& o = m.room->objects[i];
    if (o.kind == Kind::Npc && std::strcmp(o.actor, "cat") == 0 && !o.condition) cat = &o;
    if (o.kind == Kind::Npc && std::strcmp(o.actor, "cat") == 0 && o.condition && o.condition[0] == '!') cat = &o;
  }
  TEST_ASSERT_NOT_NULL(cat);
  TEST_ASSERT_NULL(press_a(m, *cat, {cat->x - 14 - 10 - 24, cat->y, Facing::Right}));
  // Da sopra conta tutto il corpo, testa compresa: si misura da oltre le orecchie.
  TEST_ASSERT_NULL(press_a(m, *cat, {cat->x, cat->y - 44 - kHeadroom, Facing::Down}));
  TEST_ASSERT_EQUAL_STRING(cat->script, press_a(m, *cat, {cat->x - 14 - 10, cat->y, Facing::Right}));
  // Accanto ma girato dall'altra parte: non risponde.
  TEST_ASSERT_NULL(press_a(m, *cat, {cat->x - 14 - 10, cat->y, Facing::Left}));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_every_object_answers_from_every_free_side_while_facing_it);
  RUN_TEST(test_characters_answer_when_touched_from_any_side);
  RUN_TEST(test_reach_stops_short_of_things_further_away);
  return UNITY_END();
}
