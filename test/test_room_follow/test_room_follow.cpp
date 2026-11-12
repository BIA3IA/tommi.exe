#include <unity.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <utility>

#include "engine/room_scene.h"
#include "platform/fake/fake_control.h"

namespace fake = platform::fake;

namespace {

using gen::map::Kind;

engine::SceneManager scenes;
engine::Input input;
uint32_t now = 0;

class ProbeRoom : public engine::RoomScene {
 public:
  ProbeRoom() : RoomScene(scenes, gen::img::sprites_tommi) {}
  const char* companion = nullptr;
  const char* companion_script = nullptr;
  const char* last_script = nullptr;
  int fallback_talks = 0;
  bool open_dialogue = false;

 protected:
  bool condition(const char*) const override { return false; }
  const char* follower(const char*) const override { return companion; }
  const char* follower_script() const override { return companion_script; }

  void on_script(const char* script) override {
    last_script = script;
    if (companion_script && std::strcmp(script, companion_script) == 0) ++fallback_talks;
    if (!open_dialogue) return;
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

void hold(uint8_t buttons, int ticks) {
  for (int i = 0; i < ticks; ++i) tick(buttons);
}

int distance(const engine::Actor& a, const engine::Actor& b) {
  return std::abs(a.x() - b.x()) + std::abs(a.y() - b.y());
}

const gen::map::Object* npc_object(const char* room, const char* actor) {
  const gen::map::Room* r = gen::map::find(room);
  for (int i = 0; i < r->object_count; ++i) {
    const auto& o = r->objects[i];
    if (o.kind == Kind::Npc && std::strcmp(o.actor, actor) == 0) return &o;
  }
  return nullptr;
}

// Una direzione in cui Tommi riesce a fare almeno 60 px: le mappe cambiano, i test no.
// Mentre prova lei resta ferma, così alla fine è ancora dietro di lui.
uint8_t open_direction(ProbeRoom& room) {
  const char* companion = room.companion;
  room.companion = nullptr;
  room.refresh_follower();
  uint8_t found = 0;
  for (uint8_t dir : {platform::BTN_RIGHT, platform::BTN_LEFT, platform::BTN_UP, platform::BTN_DOWN}) {
    const int x = room.player().x(), y = room.player().y();
    hold(dir, 25);
    tick();
    const int moved = std::abs(room.player().x() - x) + std::abs(room.player().y() - y);
    room.player().place(x, y);
    if (moved >= 60) {
      found = dir;
      break;
    }
  }
  room.companion = companion;
  room.refresh_follower();
  hold(0, 15);
  if (!found) TEST_FAIL_MESSAGE("nessuna direzione libera");
  return found;
}

void start(ProbeRoom& room, const char* map, const char* spawn) {
  TEST_ASSERT_TRUE(room.start_in(map, spawn));
  scenes.start(&room);
}

}  // namespace

void setUp() { input = engine::Input(); }
void tearDown() {}

void test_follower_leaves_her_map_spot_and_trails_tommi() {
  ProbeRoom room;
  room.companion = "bia";
  start(room, "HUB", "from_library");
  const auto* bench = npc_object("HUB", "bia");
  TEST_ASSERT_NOT_NULL(bench);
  engine::Actor* bia = room.find_actor("bia");
  TEST_ASSERT_NOT_NULL(bia);
  TEST_ASSERT_FALSE(bia->x() == bench->x && bia->y() == bench->y);
  TEST_ASSERT_LESS_OR_EQUAL(engine::RoomScene::kTrail * engine::RoomScene::kSpeed, distance(*bia, room.player()));

  const uint8_t dir = open_direction(room);
  const int x0 = bia->x(), y0 = bia->y();
  hold(dir, 20);
  TEST_ASSERT_TRUE(bia->x() != x0 || bia->y() != y0);
  TEST_ASSERT_EQUAL(static_cast<int>(room.player().facing()), static_cast<int>(bia->facing()));
  const int gap = distance(*bia, room.player());
  TEST_ASSERT_GREATER_THAN(engine::RoomScene::kSpeed * 3, gap);
  TEST_ASSERT_LESS_OR_EQUAL(engine::RoomScene::kTrail * engine::RoomScene::kSpeed * 2, gap);

  // Tommi si ferma: lei finisce il passo e poi resta lì.
  hold(0, 3);
  const int x1 = bia->x(), y1 = bia->y();
  hold(0, 30);
  TEST_ASSERT_EQUAL(x1, bia->x());
  TEST_ASSERT_EQUAL(y1, bia->y());
}

void test_follower_only_answers_when_tommi_faces_her() {
  ProbeRoom room;
  room.companion = "bia";
  start(room, "VOID", "center");
  engine::Actor* bia = room.find_actor("bia");
  TEST_ASSERT_NOT_NULL(bia);
  const auto* bia_object = npc_object("VOID", "bia");
  TEST_ASSERT_NOT_NULL(bia_object);
  const engine::Facing directions[] = {engine::Facing::Up, engine::Facing::Down, engine::Facing::Left,
                                       engine::Facing::Right};
  for (engine::Facing facing : directions) {
    const int dx = facing == engine::Facing::Right ? 24 : facing == engine::Facing::Left ? -24 : 0;
    const int dy = facing == engine::Facing::Down ? 24 : facing == engine::Facing::Up ? -24 : 0;
    tick();
    room.player().place(240, 160);
    room.player().face(facing);
    bia->place(240 - dx, 160 - dy);
    room.last_script = nullptr;
    tick(platform::BTN_A);
    TEST_ASSERT_NULL_MESSAGE(room.last_script, "Bia risponde da dietro Tommi");

    tick();
    bia->place(240 + dx, 160 + dy);
    tick(platform::BTN_A);
    TEST_ASSERT_EQUAL_STRING(bia_object->script, room.last_script);
  }
}

void test_follower_never_blocks_tommi() {
  ProbeRoom room;
  room.companion = "bia";
  start(room, "HUB", "from_library");
  const uint8_t dir = open_direction(room);
  engine::Actor* bia = room.find_actor("bia");
  int dx = 0, dy = 0;
  if (dir == platform::BTN_RIGHT) dx = 20;
  if (dir == platform::BTN_LEFT) dx = -20;
  if (dir == platform::BTN_UP) dy = -20;
  if (dir == platform::BTN_DOWN) dy = 20;
  bia->place(room.player().x() + dx, room.player().y() + dy);
  const int x = room.player().x(), y = room.player().y();
  hold(dir, 15);
  TEST_ASSERT_GREATER_OR_EQUAL(40, std::abs(room.player().x() - x) + std::abs(room.player().y() - y));
}

void test_talking_to_the_follower_runs_her_map_script_and_freezes_her() {
  ProbeRoom room;
  room.companion = "bia";
  start(room, "HUB", "from_library");
  const uint8_t dir = open_direction(room);
  hold(dir, 20);
  hold(0, 5);
  // Si gira verso di lei con un colpetto all'indietro.
  const uint8_t back = dir == platform::BTN_RIGHT  ? platform::BTN_LEFT
                       : dir == platform::BTN_LEFT ? platform::BTN_RIGHT
                       : dir == platform::BTN_UP   ? platform::BTN_DOWN
                                                   : platform::BTN_UP;
  tick(back);
  hold(0, 5);
  room.last_script = nullptr;
  room.open_dialogue = true;
  tick(platform::BTN_A);
  TEST_ASSERT_EQUAL_STRING(npc_object("HUB", "bia")->script, room.last_script);
  TEST_ASSERT_TRUE(room.dialog().is_open());

  engine::Actor* bia = room.find_actor("bia");
  const int x = bia->x(), y = bia->y();
  hold(dir, 10);
  TEST_ASSERT_EQUAL(x, bia->x());
  TEST_ASSERT_EQUAL(y, bia->y());
}

void test_a_follower_without_a_map_npc_uses_the_fallback_script() {
  ProbeRoom room;
  room.companion = "librarian";  // l'HUB non ha un NPC librarian: arriva da solo
  room.companion_script = "probe_talk";
  start(room, "HUB", "start");
  engine::Actor* librarian = room.find_actor("librarian");
  TEST_ASSERT_NOT_NULL(librarian);
  room.player().place(librarian->x(), librarian->y() + 24);
  room.player().face(engine::Facing::Up);
  tick(platform::BTN_A);
  TEST_ASSERT_EQUAL(1, room.fallback_talks);
}

void test_the_follower_comes_along_to_the_next_room() {
  ProbeRoom room;
  room.companion = "bia";
  start(room, "HUB", "from_library");
  for (int i = 0; i < 120 && std::strcmp(room.room()->name, "HUB") == 0; ++i) tick(platform::BTN_LEFT);
  for (int i = 0; i < 40 && scenes.transitioning(); ++i) tick();
  TEST_ASSERT_EQUAL_STRING("LIBRARY", room.room()->name);
  engine::Actor* bia = room.find_actor("bia");
  TEST_ASSERT_NOT_NULL(bia);
  TEST_ASSERT_TRUE(bia->visible);
  TEST_ASSERT_LESS_OR_EQUAL(engine::RoomScene::kTrail * engine::RoomScene::kSpeed, distance(*bia, room.player()));
  const auto* spot = npc_object("LIBRARY", "bia");
  if (spot) TEST_ASSERT_FALSE(bia->x() == spot->x && bia->y() == spot->y);

  const int x = bia->x();
  hold(platform::BTN_LEFT, 20);
  TEST_ASSERT_LESS_THAN(x, bia->x());
}

// Entrando in una stanza lei compare alle spalle di Tommi o di fianco, mai sulla strada davanti a lui:
// anche quando dietro c'è il muro della porta appena attraversata.
void test_entering_a_room_she_never_appears_in_front_of_tommi() {
  using engine::Facing;
  for (std::size_t r = 0; r < gen::map::kRoomCount; ++r) {
    const gen::map::Room& map = gen::map::kRooms[r];
    for (int i = 0; i < map.object_count; ++i) {
      const auto& spawn = map.objects[i];
      if (spawn.kind != Kind::Spawn) continue;
      for (Facing facing : {Facing::Up, Facing::Down, Facing::Left, Facing::Right}) {
        ProbeRoom room;
        room.companion = "bia";
        room.player().face(facing);
        TEST_ASSERT_TRUE(room.start_in(map.name, spawn.name));
        const engine::Actor* bia = room.find_actor("bia");
        TEST_ASSERT_NOT_NULL(bia);
        const int dx = bia->x() - room.player().x(), dy = bia->y() - room.player().y();
        int ahead = 0;
        if (facing == Facing::Up) ahead = -dy;
        if (facing == Facing::Down) ahead = dy;
        if (facing == Facing::Left) ahead = -dx;
        if (facing == Facing::Right) ahead = dx;
        char where[64];
        std::snprintf(where, sizeof(where), "%s %s faccia %d", map.name, spawn.name, static_cast<int>(facing));
        TEST_ASSERT_LESS_OR_EQUAL_MESSAGE(0, ahead, where);
      }
    }
  }
}

void test_stopping_the_follower_leaves_her_where_she_is() {
  ProbeRoom room;
  room.companion = "bia";
  start(room, "HUB", "from_library");
  const uint8_t dir = open_direction(room);
  hold(dir, 10);
  hold(0, 5);
  room.companion = nullptr;
  room.refresh_follower();
  engine::Actor* bia = room.find_actor("bia");
  const int x = bia->x(), y = bia->y();
  hold(dir, 10);
  TEST_ASSERT_EQUAL(x, bia->x());
  TEST_ASSERT_EQUAL(y, bia->y());

  room.companion = "bia";
  room.refresh_follower();
  hold(dir, 10);
  TEST_ASSERT_TRUE(bia->x() != x || bia->y() != y);
}

bool feet_overlap(const engine::Actor& tommi, const engine::Actor& bia) {
  return tommi.x() - 10 < bia.x() + 14 && bia.x() - 14 < tommi.x() + 10 && tommi.y() - 10 < bia.y() &&
         bia.y() - 12 < tommi.y();
}

// Tornando indietro le va incontro: lei non deve proseguire fin dove lui si è girato
// (attraversandolo), ma scansarsi e rimettersi dietro di lui.
void test_turning_back_she_makes_way_instead_of_walking_through_tommi() {
  for (const auto& turn : {std::pair<uint8_t, uint8_t>{platform::BTN_LEFT, platform::BTN_RIGHT},
                           {platform::BTN_UP, platform::BTN_DOWN}}) {
    ProbeRoom room;
    room.companion = "bia";
    start(room, "HUB", "start");
    room.player().place(300, 200);  // in mezzo alla stanza, libero in tutte e quattro le direzioni
    room.player().face(engine::Facing::Down);
    room.refresh_follower();
    room.companion = nullptr;
    room.refresh_follower();
    room.companion = "bia";
    room.refresh_follower();
    engine::Actor* bia = room.find_actor("bia");
    const bool across = turn.first == platform::BTN_LEFT;
    hold(turn.first, across ? 30 : 25);
    hold(0, 10);
    const int turn_at = across ? room.player().x() : room.player().y();
    const int behind = across ? bia->x() - turn_at : bia->y() - turn_at;
    TEST_ASSERT_GREATER_THAN(15, behind);  // lo seguiva, dalla parte da cui è venuto
    int closest = behind;
    for (int t = 0; t < 40; ++t) {
      tick(turn.second);
      TEST_ASSERT_FALSE_MESSAGE(feet_overlap(room.player(), *bia), across ? "orizzontale" : "verticale");
      const int d = across ? bia->x() - turn_at : bia->y() - turn_at;
      if (d < closest) closest = d;
    }
    TEST_ASSERT_GREATER_THAN(12, closest);
    // Ripassato oltre, lo segue di nuovo da dietro.
    hold(turn.second, 10);
    const int gap = across ? room.player().x() - bia->x() : room.player().y() - bia->y();
    TEST_ASSERT_GREATER_THAN(engine::RoomScene::kSpeed * 3, gap);
    TEST_ASSERT_LESS_OR_EQUAL(engine::RoomScene::kTrail * engine::RoomScene::kSpeed + 20, distance(*bia, room.player()));
  }
}

// Un giro stretto su se stesso non la fa andare avanti e indietro.
void test_she_does_not_jitter_when_tommi_wiggles_in_place() {
  ProbeRoom room;
  room.companion = "bia";
  start(room, "HUB", "start");
  room.player().place(300, 200);
  room.companion = nullptr;
  room.refresh_follower();
  room.companion = "bia";
  room.refresh_follower();
  engine::Actor* bia = room.find_actor("bia");
  hold(platform::BTN_LEFT, 20);
  hold(0, 10);
  const int x = bia->x(), y = bia->y();
  for (int i = 0; i < 6; ++i) {
    tick(platform::BTN_RIGHT);
    tick(platform::BTN_LEFT);
  }
  TEST_ASSERT_INT_WITHIN(engine::RoomScene::kSpeed * 2, x, bia->x());
  TEST_ASSERT_INT_WITHIN(engine::RoomScene::kSpeed * 2, y, bia->y());
}

// Arrivata dopo di lui, esce dalla porta da cui è entrato Tommi, non da un'altra.
void test_a_late_follower_comes_through_the_door_tommi_used() {
  const struct {
    const char* spawn;
    uint8_t away;
  } doors[] = {{"from_library", platform::BTN_RIGHT},
               {"from_station", platform::BTN_LEFT},
               {"from_aula", platform::BTN_DOWN},
               {"from_observer", platform::BTN_UP}};
  for (const auto& door : doors) {
    ProbeRoom room;
    room.companion = "bia";
    start(room, "HUB", door.spawn);
    const int x0 = room.player().x(), y0 = room.player().y();
    room.follower_arrives_later(10);
    engine::Actor* bia = room.find_actor("bia");
    // Finché lui resta sulla soglia lei non può uscire.
    hold(0, 20);
    const bool waited = !bia->visible;
    hold(door.away, 12);
    for (int i = 0; i < 20 && !bia->visible; ++i) tick();
    TEST_ASSERT_TRUE_MESSAGE(bia->visible, door.spawn);
    // Esce fra il passaggio e il punto in cui è entrato lui, senza pestarlo.
    TEST_ASSERT_LESS_OR_EQUAL_MESSAGE(28, std::abs(bia->x() - x0) + std::abs(bia->y() - y0), door.spawn);
    TEST_ASSERT_FALSE_MESSAGE(feet_overlap(room.player(), *bia), door.spawn);
    if (std::strcmp(door.spawn, "from_station") == 0) TEST_ASSERT_TRUE(waited);
  }
}

void test_scripted_walk_takes_time_and_arrives() {
  ProbeRoom room;
  start(room, "HUB", "start");
  engine::Actor* bia = room.find_actor("bia");
  const int tx = bia->x() + 60, ty = bia->y() + 45;
  TEST_ASSERT_TRUE(room.walk("bia", tx, ty));
  TEST_ASSERT_FALSE(room.walk("nessuno", tx, ty));
  tick();
  TEST_ASSERT_TRUE(room.walking());
  TEST_ASSERT_FALSE(bia->x() == tx && bia->y() == ty);
  int ticks = 1;
  while (room.walking() && ticks < 200) {
    tick();
    ++ticks;
  }
  TEST_ASSERT_FALSE(room.walking());
  TEST_ASSERT_EQUAL(tx, bia->x());
  TEST_ASSERT_EQUAL(ty, bia->y());
  TEST_ASSERT_GREATER_OR_EQUAL(60 / engine::RoomScene::kSpeed + 10, ticks);
}

void test_scripted_walk_goes_on_during_a_dialogue() {
  ProbeRoom room;
  start(room, "HUB", "start");
  engine::DialogBox::Line line;
  line.text = "aspetta";
  room.say(line);
  TEST_ASSERT_TRUE(room.walk("tommi", room.player().x() - 30, room.player().y()));
  hold(0, 20);
  TEST_ASSERT_FALSE(room.walking());
}

void test_npcs_without_spots_stay_put() {
  ProbeRoom room;
  start(room, "HUB", "start");
  engine::Actor* bia = room.find_actor("bia");
  const int x = bia->x(), y = bia->y();
  hold(0, 400);
  TEST_ASSERT_EQUAL(x, bia->x());
  TEST_ASSERT_EQUAL(y, bia->y());
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_follower_leaves_her_map_spot_and_trails_tommi);
  RUN_TEST(test_follower_only_answers_when_tommi_faces_her);
  RUN_TEST(test_follower_never_blocks_tommi);
  RUN_TEST(test_talking_to_the_follower_runs_her_map_script_and_freezes_her);
  RUN_TEST(test_a_follower_without_a_map_npc_uses_the_fallback_script);
  RUN_TEST(test_the_follower_comes_along_to_the_next_room);
  RUN_TEST(test_entering_a_room_she_never_appears_in_front_of_tommi);
  RUN_TEST(test_stopping_the_follower_leaves_her_where_she_is);
  RUN_TEST(test_turning_back_she_makes_way_instead_of_walking_through_tommi);
  RUN_TEST(test_she_does_not_jitter_when_tommi_wiggles_in_place);
  RUN_TEST(test_a_late_follower_comes_through_the_door_tommi_used);
  RUN_TEST(test_scripted_walk_takes_time_and_arrives);
  RUN_TEST(test_scripted_walk_goes_on_during_a_dialogue);
  RUN_TEST(test_npcs_without_spots_stay_put);
  return UNITY_END();
}
