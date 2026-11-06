#include <unity.h>

#include <cstdlib>
#include <cstring>
#include <string>

#include "../support/story_harness.h"
#include "engine/save.h"

using namespace harness;

namespace {

// Al primo dialogo fa camminare Bia invece di mostrare la battuta: così si vede se lo script aspetta.
class Walker : public game::StoryRoom {
 public:
  using StoryRoom::StoryRoom;
  const char* walk_spawn = nullptr;
  int lines = 0;

 private:
  void dialogue(const engine::ScriptSpeaker*, const char*, const char*) override {
    if (lines++ == 0 && walk_spawn) walk_to("bia", walk_spawn);
  }
};

void set_flag(engine::GameState& state, const char* name, bool value) {
  for (std::size_t i = 0; i < gen::story::kFlagCount; ++i) {
    if (std::strcmp(gen::story::kFlagNames[i].name, name) == 0) {
      state.flags[gen::story::kFlagNames[i].id] = value;
      return;
    }
  }
  TEST_FAIL_MESSAGE(name);
}

const gen::map::Object* bia_object(const char* room) {
  const gen::map::Room* r = gen::map::find(room);
  for (int i = 0; i < r->object_count; ++i) {
    const auto& o = r->objects[i];
    if (o.kind == gen::map::Kind::Npc && std::strcmp(o.actor, "bia") == 0) return &o;
  }
  return nullptr;
}

bool at_map_spot(const engine::Actor& a, const char* room) {
  const auto* o = bia_object(room);
  return o && a.x() == o->x && a.y() == o->y;
}

int distance(const engine::Actor& a, const engine::Actor& b) {
  return std::abs(a.x() - b.x()) + std::abs(a.y() - b.y());
}

// tick() del giocatore automatico rilascia i tasti prima dell'update: per camminare servono tenuti giù.
void step(uint8_t buttons, int ticks) {
  for (int t = 0; t < ticks; ++t) {
    fake::set_buttons(buttons);
    for (int ms = 0; ms < 33; ++ms) input.poll(++now);
    input.update();
    scenes.update(input);
  }
  fake::set_buttons(0);
}

void settle(game::StoryRoom& room) {
  // L'arrivo in una stanza può avviare una scena: la si lascia finire.
  for (int i = 0; i < 5; ++i) tick();
  play(room, nullptr, 0);
}

// Scene d'arrivo, eventuale bia_enter_<stanza> e la camminata verso il suo posto, fino in fondo.
void settle_walks(game::StoryRoom& room) {
  for (int round = 0; round < 3; ++round) {
    settle(room);
    for (int i = 0; i < 400 && room.walking(); ++i) tick();
  }
  TEST_ASSERT_FALSE(room.walking());
  TEST_ASSERT_FALSE(room.script_running());
}

engine::GameState following() {
  engine::GameState state;
  set_flag(state, "bia_met", true);
  set_flag(state, "bia_following", true);
  set_flag(state, "seen_hub_arrival", true);
  return state;
}

bool stays_put(game::StoryRoom& room, const engine::Actor& bia) {
  const int x = bia.x(), y = bia.y();
  step(platform::BTN_LEFT, 8);
  step(platform::BTN_DOWN, 8);
  (void)room;
  return bia.x() == x && bia.y() == y;
}

bool follows(game::StoryRoom& room, const engine::Actor& bia) {
  for (int i = 0; i < 3; ++i) tick();
  const int x = bia.x(), y = bia.y();
  for (uint8_t dir : {platform::BTN_LEFT, platform::BTN_RIGHT, platform::BTN_UP, platform::BTN_DOWN}) {
    step(dir, 12);
    if (bia.x() != x || bia.y() != y) return true;
  }
  (void)room;
  return false;
}

struct Arrival {
  const char* room;
  const char* spawn;
  const char* seen;
  const char* memory;
};

constexpr Arrival kArrivals[] = {
    {"LIBRARY", "from_hub", "seen_library_arrival", "memory_1"},
    {"STATION", "from_hub", "seen_station_arrival", "memory_2"},
    {"AULA", "from_hub", "seen_aula_arrival", "memory_aula"},
    {"OBSERVER", "from_hub", "seen_observer_arrival", "memory_3"},
};

// Tiene le battute invece di mostrarle, per vedere quale script è partito.
class Listener : public game::StoryRoom {
 public:
  using StoryRoom::StoryRoom;
  std::string said;

 private:
  void dialogue(const engine::ScriptSpeaker*, const char*, const char* text) override {
    said += text;
    said += '\n';
  }
};

}  // namespace

void setUp() { fake::clear_save(); }
void tearDown() {}

void test_follow_flag_survives_save_and_load() {
  {
    engine::GameState state;
    set_flag(state, "bia_met", true);
    set_flag(state, "seen_hub_arrival", true);
    game::StoryRoom room(scenes, state, synth);
    TEST_ASSERT_TRUE(room.start_in("HUB", "start"));
    scenes.start(&room);
    settle(room);
    set_flag(state, "bia_following", true);
    room.refresh_follower();
    engine::SavePoint where = {};
    std::snprintf(where.room, sizeof(where.room), "HUB");
    std::snprintf(where.spawn, sizeof(where.spawn), "start");
    TEST_ASSERT_TRUE(engine::save_game(state, where));
  }
  engine::GameState loaded;
  engine::SavePoint where;
  TEST_ASSERT_TRUE(engine::load_game(loaded, where));
  TEST_ASSERT_EQUAL(1, flag(loaded, "bia_following"));
  game::StoryRoom room(scenes, loaded, synth);
  TEST_ASSERT_TRUE(room.start_in(where.room, where.spawn));
  scenes.start(&room);
  engine::Actor* bia = room.find_actor("bia");
  TEST_ASSERT_NOT_NULL(bia);
  TEST_ASSERT_FALSE(at_map_spot(*bia, "HUB"));
  TEST_ASSERT_LESS_OR_EQUAL(engine::RoomScene::kTrail * engine::RoomScene::kSpeed, distance(*bia, room.player()));
}

void test_follow_and_stay_take_effect_in_the_current_room() {
  engine::GameState state;
  set_flag(state, "bia_met", true);
  set_flag(state, "seen_hub_arrival", true);
  game::StoryRoom room(scenes, state, synth);
  room.start_in("HUB", "start");
  scenes.start(&room);
  settle(room);
  engine::Actor* bia = room.find_actor("bia");
  TEST_ASSERT_TRUE(at_map_spot(*bia, "HUB"));

  // Quello che fa "special bia_follow": il flag salvato, poi la stanza lo rilegge.
  set_flag(state, "bia_following", true);
  room.refresh_follower();
  const int x = bia->x(), y = bia->y();
  step(platform::BTN_UP, 25);
  TEST_ASSERT_TRUE(bia->x() != x || bia->y() != y);

  set_flag(state, "bia_following", false);
  room.refresh_follower();
  const int sx = bia->x(), sy = bia->y();
  step(platform::BTN_DOWN, 10);
  TEST_ASSERT_EQUAL(sx, bia->x());
  TEST_ASSERT_EQUAL(sy, bia->y());
}

void test_no_follower_in_the_void() {
  engine::GameState state;
  set_flag(state, "bia_following", true);
  game::StoryRoom room(scenes, state, synth);
  room.start_in("VOID", "center");
  scenes.start(&room);
  engine::Actor* bia = room.find_actor("bia");
  if (bia) TEST_ASSERT_TRUE(at_map_spot(*bia, "VOID"));
}

void test_talking_to_the_follower_runs_her_script_and_she_waits() {
  engine::GameState state;
  set_flag(state, "bia_met", true);
  set_flag(state, "seen_hub_arrival", true);
  set_flag(state, "bia_following", true);
  game::StoryRoom room(scenes, state, synth);
  room.start_in("HUB", "start");
  scenes.start(&room);
  settle(room);
  engine::Actor* bia = room.find_actor("bia");
  step(platform::BTN_UP, 20);
  for (int i = 0; i < 5; ++i) tick();
  step(platform::BTN_DOWN, 1);  // si gira verso di lei
  for (int i = 0; i < 3; ++i) tick();
  TEST_ASSERT_FALSE(room.script_running());
  tick(platform::BTN_A);
  TEST_ASSERT_TRUE(room.script_running());
  const int x = bia->x(), y = bia->y();
  step(platform::BTN_UP, 10);
  TEST_ASSERT_EQUAL(x, bia->x());
  TEST_ASSERT_EQUAL(y, bia->y());
}

void test_script_waits_until_the_walk_arrives() {
  engine::GameState state;
  set_flag(state, "bia_met", true);
  set_flag(state, "seen_hub_arrival", true);
  set_flag(state, "bia_met", false);  // il primo incontro comincia con una battuta
  Walker room(scenes, state, synth);
  room.start_in("HUB", "start");
  scenes.start(&room);
  settle(room);
  const gen::map::Object* spawn = room.find_spawn("start");
  TEST_ASSERT_NOT_NULL(spawn);
  room.walk_spawn = "start";
  room.lines = 0;
  TEST_ASSERT_TRUE(room.run(bia_object("HUB")->script));
  tick();
  TEST_ASSERT_EQUAL(1, room.lines);
  engine::Actor* bia = room.find_actor("bia");
  for (int i = 0; i < 5; ++i) {
    tick();
    TEST_ASSERT_TRUE(room.walking());
    TEST_ASSERT_EQUAL(1, room.lines);
    TEST_ASSERT_TRUE(room.script_running());
  }
  for (int i = 0; i < 300 && room.walking(); ++i) tick();
  TEST_ASSERT_FALSE(room.walking());
  TEST_ASSERT_EQUAL(spawn->x, bia->x());
  TEST_ASSERT_EQUAL(spawn->y, bia->y());
  tick();
  TEST_ASSERT_TRUE(room.lines > 1 || room.choice_menu().is_open() || !room.script_running());
}

void test_first_meeting_in_the_hub_starts_the_follow() {
  engine::GameState state;
  set_flag(state, "seen_hub_arrival", true);
  game::StoryRoom room(scenes, state, synth);
  room.start_in("HUB", "start");
  scenes.start(&room);
  settle(room);
  engine::Actor* bia = room.find_actor("bia");
  TEST_ASSERT_TRUE(at_map_spot(*bia, "HUB"));
  room.player().place(bia->x() + 64, bia->y() + 32);
  TEST_ASSERT_TRUE(room.run("bia_hub"));
  const int yes = 0;
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, &yes, 1));
  TEST_ASSERT_EQUAL(1, flag(state, "bia_met"));
  TEST_ASSERT_EQUAL(1, flag(state, "bia_following"));
  // È scesa dalla panchina per il bacino: accanto a lui, girati uno verso l'altra.
  TEST_ASSERT_FALSE(at_map_spot(*bia, "HUB"));
  TEST_ASSERT_EQUAL(room.player().y(), bia->y());
  TEST_ASSERT_EQUAL(28, room.player().x() - bia->x());
  TEST_ASSERT_EQUAL(static_cast<int>(engine::Facing::Right), static_cast<int>(bia->facing()));
  TEST_ASSERT_EQUAL(static_cast<int>(engine::Facing::Left), static_cast<int>(room.player().facing()));
  TEST_ASSERT_TRUE(follows(room, *bia));
}

void test_she_follows_across_rooms() {
  engine::GameState state = following();
  game::StoryRoom room(scenes, state, synth);
  room.start_in("HUB", "from_library");
  scenes.start(&room);
  settle(room);
  for (int i = 0; i < 40 && room.room() && std::strcmp(room.room()->name, "LIBRARY") != 0; ++i) {
    step(platform::BTN_LEFT, 1);
  }
  for (int i = 0; i < 60 && scenes.transitioning(); ++i) tick();
  TEST_ASSERT_EQUAL_STRING("LIBRARY", room.room()->name);
  // È la stessa Bia della mappa, staccata dal suo posto: non ce n'è una seconda al suo posto.
  engine::Actor* bia = room.find_actor("bia");
  TEST_ASSERT_TRUE(bia->visible);
  TEST_ASSERT_FALSE(at_map_spot(*bia, "LIBRARY"));
  TEST_ASSERT_LESS_OR_EQUAL(engine::RoomScene::kTrail * engine::RoomScene::kSpeed + engine::RoomScene::kSpeed,
                            distance(*bia, room.player()));
}

void test_each_memory_room_sends_her_to_her_spot_on_arrival_and_on_return() {
  for (const Arrival& a : kArrivals) {
    for (int returning = 0; returning < 2; ++returning) {
      engine::GameState state = following();
      set_flag(state, "memory_1", true);
      set_flag(state, "memory_2", true);
      set_flag(state, "memory_aula", true);
      set_flag(state, a.memory, false);
      if (returning) set_flag(state, a.seen, true);
      game::StoryRoom room(scenes, state, synth);
      TEST_ASSERT_TRUE(room.start_in(a.room, a.spawn));
      scenes.start(&room);
      engine::Actor* bia = room.find_actor("bia");
      TEST_ASSERT_NOT_NULL_MESSAGE(bia, a.room);
      TEST_ASSERT_FALSE_MESSAGE(at_map_spot(*bia, a.room), a.room);
      settle_walks(room);
      TEST_ASSERT_EQUAL_MESSAGE(1, flag(state, a.seen), a.room);
      TEST_ASSERT_TRUE_MESSAGE(at_map_spot(*bia, a.room), a.room);
      TEST_ASSERT_TRUE_MESSAGE(bia->visible, a.room);
      TEST_ASSERT_TRUE_MESSAGE(stays_put(room, *bia), a.room);
      TEST_ASSERT_EQUAL_MESSAGE(1, flag(state, "bia_following"), a.room);
    }
  }
}

void test_after_the_seal_she_keeps_following_in_that_room() {
  for (const Arrival& a : kArrivals) {
    engine::GameState state = following();
    set_flag(state, a.seen, true);
    set_flag(state, a.memory, true);
    game::StoryRoom room(scenes, state, synth);
    TEST_ASSERT_TRUE(room.start_in(a.room, a.spawn));
    scenes.start(&room);
    settle_walks(room);
    engine::Actor* bia = room.find_actor("bia");
    TEST_ASSERT_FALSE_MESSAGE(at_map_spot(*bia, a.room), a.room);
    TEST_ASSERT_TRUE_MESSAGE(follows(room, *bia), a.room);
  }
}

void test_leaving_the_room_she_stayed_in_brings_her_along() {
  engine::GameState state = following();
  set_flag(state, "seen_station_arrival", true);
  set_flag(state, "memory_1", true);
  game::StoryRoom room(scenes, state, synth);
  room.start_in("STATION", "from_hub");
  scenes.start(&room);
  settle_walks(room);
  TEST_ASSERT_TRUE(at_map_spot(*room.find_actor("bia"), "STATION"));
  for (int i = 0; i < 40 && std::strcmp(room.room()->name, "HUB") != 0; ++i) step(platform::BTN_LEFT, 1);
  for (int i = 0; i < 60 && scenes.transitioning(); ++i) tick();
  TEST_ASSERT_EQUAL_STRING("HUB", room.room()->name);
  settle(room);
  engine::Actor* bia = room.find_actor("bia");
  TEST_ASSERT_FALSE(at_map_spot(*bia, "HUB"));
  TEST_ASSERT_TRUE(follows(room, *bia));
}

void test_talking_to_her_works_at_her_spot_and_while_following() {
  engine::GameState state = following();
  set_flag(state, "memory_1", true);
  set_flag(state, "seen_station_arrival", true);
  Listener room(scenes, state, synth);
  room.start_in("STATION", "from_hub");
  scenes.start(&room);
  settle_walks(room);
  engine::Actor* bia = room.find_actor("bia");
  TEST_ASSERT_TRUE(at_map_spot(*bia, "STATION"));
  room.player().place(bia->x() - 24, bia->y());
  room.player().face(engine::Facing::Right);
  room.said.clear();
  tick(platform::BTN_A);
  TEST_ASSERT_TRUE(room.script_running());
  const int bye = 3;
  play(room, &bye, 1);
  TEST_ASSERT_NOT_EQUAL(std::string::npos, room.said.find("Hai aperto un banco al mercatino?"));

  // Col sigillo preso torna a seguirlo, e parlarle apre ancora il menu della stazione.
  set_flag(state, "memory_2", true);
  set_flag(state, "kiss_2", true);
  TEST_ASSERT_TRUE(room.run("bia_rejoin"));
  play(room, nullptr, 0);
  TEST_ASSERT_TRUE(follows(room, *bia));
  room.player().place(bia->x() - 24, bia->y());
  room.player().face(engine::Facing::Right);
  tick();
  room.said.clear();
  tick(platform::BTN_A);
  TEST_ASSERT_TRUE(room.script_running());
  play(room, &bye, 1);
  TEST_ASSERT_NOT_EQUAL(std::string::npos, room.said.find("È finta, quindi non bagna."));
}

void test_reload_mid_room_puts_her_back_at_her_spot() {
  {
    engine::GameState state = following();
    set_flag(state, "memory_1", true);
    game::StoryRoom room(scenes, state, synth);
    room.start_in("STATION", "from_hub");
    scenes.start(&room);
    settle_walks(room);
    TEST_ASSERT_TRUE(at_map_spot(*room.find_actor("bia"), "STATION"));
  }
  engine::GameState loaded;
  engine::SavePoint where;
  TEST_ASSERT_TRUE(engine::load_game(loaded, where));
  TEST_ASSERT_EQUAL_STRING("STATION", where.room);
  TEST_ASSERT_EQUAL(1, flag(loaded, "bia_following"));
  game::StoryRoom room(scenes, loaded, synth);
  TEST_ASSERT_TRUE(room.start_in(where.room, where.spawn));
  scenes.start(&room);
  settle_walks(room);
  engine::Actor* bia = room.find_actor("bia");
  TEST_ASSERT_TRUE(at_map_spot(*bia, "STATION"));
  TEST_ASSERT_TRUE(stays_put(room, *bia));
}

void test_kiss_scenes_bring_her_next_to_tommi() {
  const struct {
    const char* room;
    const char* label;
    const char* memory;
  } scenes_with_kiss[] = {
      {"STATION", "station_kiss", "memory_2"},
      {"OBSERVER", "observer_kiss", "memory_3"},
  };
  for (const auto& k : scenes_with_kiss) {
    engine::GameState state = following();
    set_flag(state, "memory_1", true);
    set_flag(state, "memory_2", true);
    set_flag(state, "memory_aula", true);
    set_flag(state, "seen_station_arrival", true);
    set_flag(state, "seen_observer_arrival", true);
    set_flag(state, k.memory, false);
    game::StoryRoom room(scenes, state, synth);
    room.start_in(k.room, "from_hub");
    scenes.start(&room);
    settle_walks(room);
    engine::Actor* bia = room.find_actor("bia");
    TEST_ASSERT_TRUE_MESSAGE(at_map_spot(*bia, k.room), k.room);
    TEST_ASSERT_TRUE(room.run(k.label));
    const int yes = 0;
    play(room, &yes, 1);
    TEST_ASSERT_EQUAL_MESSAGE(room.player().y(), bia->y(), k.room);
    TEST_ASSERT_EQUAL_MESSAGE(28, std::abs(room.player().x() - bia->x()), k.room);
  }
}

// Finita la sfida non lo segue subito: resta sul tappeto, e anche ricaricando è ancora lì.
void test_after_the_library_she_stays_until_tommi_leaves() {
  {
    engine::GameState state = following();
    set_flag(state, "seen_library_arrival", true);
    game::StoryRoom room(scenes, state, synth);
    room.start_in("LIBRARY", "from_hub");
    scenes.start(&room);
    settle_walks(room);
    engine::Actor* bia = room.find_actor("bia");
    TEST_ASSERT_TRUE(at_map_spot(*bia, "LIBRARY"));
    TEST_ASSERT_TRUE(room.run("library_shelf_solved"));
    play(room, nullptr, 0);
    TEST_ASSERT_EQUAL(1, flag(state, "memory_1"));
    TEST_ASSERT_EQUAL(1, flag(state, "bia_following"));
    TEST_ASSERT_EQUAL(1, flag(state, "bia_catching_up"));
    TEST_ASSERT_TRUE(at_map_spot(*bia, "LIBRARY"));
    TEST_ASSERT_TRUE(stays_put(room, *bia));
  }
  engine::GameState loaded;
  engine::SavePoint where;
  TEST_ASSERT_TRUE(engine::load_game(loaded, where));
  TEST_ASSERT_EQUAL(1, flag(loaded, "bia_catching_up"));
  game::StoryRoom room(scenes, loaded, synth);
  TEST_ASSERT_TRUE(room.start_in(where.room, where.spawn));
  scenes.start(&room);
  settle_walks(room);
  engine::Actor* bia = room.find_actor("bia");
  TEST_ASSERT_TRUE(at_map_spot(*bia, "LIBRARY"));
  TEST_ASSERT_TRUE(stays_put(room, *bia));
}

// Uscito lui, lei esce un attimo dopo dalla porta della Biblioteca e lo raggiunge, anche se
// nel frattempo si è allontanato.
void test_leaving_the_library_she_comes_out_after_him_and_catches_up() {
  engine::GameState state = following();
  set_flag(state, "seen_library_arrival", true);
  set_flag(state, "seen_library_exit", true);
  set_flag(state, "seen_hub_return_1", true);
  game::StoryRoom room(scenes, state, synth);
  room.start_in("LIBRARY", "from_hub");
  scenes.start(&room);
  settle_walks(room);
  TEST_ASSERT_TRUE(room.run("library_shelf_solved"));
  play(room, nullptr, 0);
  for (int i = 0; i < 60 && std::strcmp(room.room()->name, "HUB") != 0; ++i) step(platform::BTN_RIGHT, 1);
  for (int i = 0; i < 60 && scenes.transitioning(); ++i) tick();
  TEST_ASSERT_EQUAL_STRING("HUB", room.room()->name);
  TEST_ASSERT_EQUAL(0, flag(state, "bia_catching_up"));
  engine::Actor* bia = room.find_actor("bia");
  TEST_ASSERT_NOT_NULL(bia);
  TEST_ASSERT_FALSE(bia->visible);

  step(platform::BTN_RIGHT, 12);
  step(platform::BTN_DOWN, 10);
  int waited = 0;
  while (!bia->visible && waited < 90) {
    tick();
    ++waited;
  }
  TEST_ASSERT_TRUE(bia->visible);
  const gen::map::Object* door = nullptr;
  for (int i = 0; i < room.room()->object_count; ++i) {
    const auto& o = room.room()->objects[i];
    if (o.kind == gen::map::Kind::Exit && std::strcmp(o.to_room, "LIBRARY") == 0) door = &o;
  }
  TEST_ASSERT_NOT_NULL(door);
  // Appena comparsa ha già fatto il primo passo verso di lui.
  TEST_ASSERT_INT_WITHIN(2 * engine::RoomScene::kSpeed + 1, door->x + door->w, bia->x());
  TEST_ASSERT_GREATER_THAN(engine::RoomScene::kTrail * engine::RoomScene::kSpeed, distance(*bia, room.player()));

  for (int i = 0; i < 120 && distance(*bia, room.player()) > engine::RoomScene::kTrail * engine::RoomScene::kSpeed; ++i) {
    tick();
  }
  TEST_ASSERT_LESS_OR_EQUAL(engine::RoomScene::kTrail * engine::RoomScene::kSpeed, distance(*bia, room.player()));
  TEST_ASSERT_TRUE(follows(room, *bia));

  // Il salvataggio fatto entrando nell'HUB la dà già al seguito.
  engine::GameState loaded;
  engine::SavePoint where;
  TEST_ASSERT_TRUE(engine::load_game(loaded, where));
  TEST_ASSERT_EQUAL_STRING("HUB", where.room);
  TEST_ASSERT_EQUAL(0, flag(loaded, "bia_catching_up"));
  TEST_ASSERT_EQUAL(1, flag(loaded, "bia_following"));
}

void test_old_saves_without_follow_join_when_talked_to() {
  engine::GameState state;
  set_flag(state, "seen_hub_arrival", true);
  set_flag(state, "bia_met", true);
  set_flag(state, "kiss_1", true);
  game::StoryRoom room(scenes, state, synth);
  room.start_in("HUB", "start");
  scenes.start(&room);
  settle(room);
  TEST_ASSERT_TRUE(room.run("bia_hub"));
  const int bye = 3;
  play(room, &bye, 1);
  TEST_ASSERT_EQUAL(1, flag(state, "bia_following"));
}

// I piedi di Bia (come quelli di Tommi) non devono mai toccare un tile solido o un muro della mappa.
bool feet_on_wall(const gen::map::Room& room, const engine::Actor& a) {
  const int x0 = a.x() - 10, x1 = a.x() + 10, y0 = a.y() - 10, y1 = a.y();
  for (int cy = y0 / 32; cy <= (y1 - 1) / 32; ++cy) {
    for (int cx = x0 / 32; cx <= (x1 - 1) / 32; ++cx) {
      if (room.solid[cy * gen::map::kWidth + cx]) return true;
    }
  }
  for (int i = 0; i < room.object_count; ++i) {
    const auto& o = room.objects[i];
    if (o.kind == gen::map::Kind::Wall && x0 < o.x + o.w && o.x < x1 && y0 < o.y + o.h && o.y < y1) return true;
  }
  return false;
}

void test_walking_to_her_spot_goes_around_walls() {
  for (const Arrival& a : kArrivals) {
    engine::GameState state = following();
    set_flag(state, "memory_1", true);
    set_flag(state, "memory_2", true);
    set_flag(state, "memory_aula", true);
    set_flag(state, a.memory, false);
    set_flag(state, a.seen, true);
    game::StoryRoom room(scenes, state, synth);
    TEST_ASSERT_TRUE(room.start_in(a.room, a.spawn));
    scenes.start(&room);
    engine::Actor* bia = room.find_actor("bia");
    bool started = false;
    int shots = 0;
    for (int t = 0; t < 600; ++t) {
      tick();
      if (room.walking()) {
        started = true;
        TEST_ASSERT_FALSE_MESSAGE(feet_on_wall(*room.room(), *bia), a.room);
        if (shots++ == 30) {
          char name[48];
          std::snprintf(name, sizeof(name), "bia_walk_%s", a.room);
          snapshot(room, name);
        }
      } else if (started) {
        break;
      }
    }
    TEST_ASSERT_TRUE_MESSAGE(started, a.room);
    TEST_ASSERT_TRUE_MESSAGE(at_map_spot(*bia, a.room), a.room);
  }
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_follow_flag_survives_save_and_load);
  RUN_TEST(test_follow_and_stay_take_effect_in_the_current_room);
  RUN_TEST(test_no_follower_in_the_void);
  RUN_TEST(test_talking_to_the_follower_runs_her_script_and_she_waits);
  RUN_TEST(test_script_waits_until_the_walk_arrives);
  RUN_TEST(test_first_meeting_in_the_hub_starts_the_follow);
  RUN_TEST(test_she_follows_across_rooms);
  RUN_TEST(test_each_memory_room_sends_her_to_her_spot_on_arrival_and_on_return);
  RUN_TEST(test_after_the_seal_she_keeps_following_in_that_room);
  RUN_TEST(test_leaving_the_room_she_stayed_in_brings_her_along);
  RUN_TEST(test_talking_to_her_works_at_her_spot_and_while_following);
  RUN_TEST(test_reload_mid_room_puts_her_back_at_her_spot);
  RUN_TEST(test_kiss_scenes_bring_her_next_to_tommi);
  RUN_TEST(test_after_the_library_she_stays_until_tommi_leaves);
  RUN_TEST(test_leaving_the_library_she_comes_out_after_him_and_catches_up);
  RUN_TEST(test_old_saves_without_follow_join_when_talked_to);
  RUN_TEST(test_walking_to_her_spot_goes_around_walls);
  return UNITY_END();
}
