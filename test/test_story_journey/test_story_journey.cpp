#include <unity.h>

#include <cstring>

#include "engine/save.h"
#include "game/birthday_scene.h"
#include "game/companion_room.h"
#include "game/name_entry_scene.h"
#include "../support/story_harness.h"

using namespace harness;

namespace {

void set_flag(engine::GameState& state, const char* name) {
  for (std::size_t i = 0; i < gen::story::kFlagCount; ++i) {
    if (std::strcmp(gen::story::kFlagNames[i].name, name) == 0) {
      state.flags[gen::story::kFlagNames[i].id] = true;
      return;
    }
  }
  TEST_FAIL_MESSAGE(name);
}

void finish(game::StoryRoom& room, const int* answers = nullptr, int count = 0) {
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, answers, count));
  for (int i = 0; scenes.transitioning() && i < 120; ++i) tick();
  TEST_ASSERT_FALSE(scenes.transitioning());
}

void passage(game::StoryRoom& room, int x, int y, engine::Facing facing) {
  room.player().place(x, y);
  room.player().face(facing);
  tick(platform::BTN_A);
  finish(room);
}

void touch(game::StoryRoom& room, const char* name) {
  for (int i = 0; i < room.room()->object_count; ++i) {
    const auto& o = room.room()->objects[i];
    if (std::strcmp(o.name, name) != 0) continue;
    room.player().place(o.x + o.w / 2, o.y + o.h / 2);
    tick();
    finish(room);
    return;
  }
  TEST_FAIL_MESSAGE(name);
}

// Bia è arrivata dove doveva andare: le sue camminate non bloccano gli script.
bool bia_at_her_spot(game::StoryRoom& room) {
  for (int i = 0; i < 400 && room.walking(); ++i) tick();
  const engine::Actor* bia = room.find_actor("bia");
  for (int i = 0; bia && i < room.room()->object_count; ++i) {
    const auto& o = room.room()->objects[i];
    if (o.kind == gen::map::Kind::Npc && std::strcmp(o.actor, "bia") == 0) return bia->x() == o.x && bia->y() == o.y;
  }
  return false;
}

void saved_in(const char* room_name, const char* memory) {
  engine::GameState saved;
  engine::SavePoint where;
  TEST_ASSERT_TRUE(engine::load_game(saved, where));
  TEST_ASSERT_EQUAL_STRING(room_name, where.room);
  TEST_ASSERT_EQUAL(1, flag(saved, memory));
}

}  // namespace

void setUp() {
  input = engine::Input();
  fake::clear_save();
}
void tearDown() {}

void test_passages_stay_locked_until_their_seals() {
  engine::GameState state;
  set_flag(state, "seen_hub_arrival");
  game::StoryRoom room(scenes, state, synth);
  TEST_ASSERT_TRUE(room.start_in("HUB", "start"));
  scenes.start(&room);

  passage(room, 436, 200, engine::Facing::Right);
  TEST_ASSERT_EQUAL_STRING("HUB", room.room()->name);
  passage(room, 240, 286, engine::Facing::Down);
  TEST_ASSERT_EQUAL_STRING("HUB", room.room()->name);
  set_flag(state, "memory_1");
  passage(room, 240, 286, engine::Facing::Down);
  TEST_ASSERT_EQUAL_STRING("HUB", room.room()->name);
  TEST_ASSERT_EQUAL(0, flag(state, "seen_station_arrival"));
  TEST_ASSERT_EQUAL(0, flag(state, "seen_observer_arrival"));
}

void test_boot_to_companion_with_kuromi_and_a_saved_restart() {
  engine::GameState state;
  game::StoryRoom room(scenes, state, synth);
  TEST_ASSERT_TRUE(room.start_in("VOID", "center"));
  scenes.start(&room);
  TEST_ASSERT_TRUE(room.run("boot"));
  const int boot[] = {1, 2};
  finish(room, boot, 2);
  TEST_ASSERT_EQUAL_STRING("HUB", room.room()->name);
  tick();
  finish(room);
  TEST_ASSERT_EQUAL(1, flag(state, "seen_hub_arrival"));
  const int kiss = 0;
  TEST_ASSERT_TRUE(room.run("bia_hub"));
  finish(room, &kiss, 1);
  TEST_ASSERT_EQUAL(1, flag(state, "bia_following"));
  touch(room, "to_library");
  TEST_ASSERT_EQUAL_STRING("LIBRARY", room.room()->name);
  tick();
  finish(room);
  TEST_ASSERT_EQUAL(1, flag(state, "seen_library_arrival"));
  TEST_ASSERT_TRUE(bia_at_her_spot(room));
  // Accusa sbagliata: il Custode, "mancava la corrente".
  const int wrong[] = {0, 1};
  for (int i = 0; i < 2; ++i) {
    TEST_ASSERT_TRUE(room.run("library_accuse"));
    finish(room, wrong, 2);
  }
  TEST_ASSERT_EQUAL(2, counter(state, "library_errors"));
  // Aiuto di Bia, poi l'Orologiaia: alle 09:12 mancava la corrente.
  const int help_then_solve[] = {3, 1, 1};
  TEST_ASSERT_TRUE(room.run("library_accuse"));
  finish(room, help_then_solve, 3);
  TEST_ASSERT_EQUAL(0, flag(state, "memory_1"));
  // Scaffale dei nomi, da A N R U Y a N A Y R U: scambi 1-2, 3-5 e 4-5.
  const int shelf[] = {0, 0, 1, 0, 2, 3, 1, 0, 3, 0, 3, 1};
  TEST_ASSERT_TRUE(room.run("library_name_shelf"));
  finish(room, shelf, 12);
  TEST_ASSERT_EQUAL(1, flag(state, "memory_1"));
  // Resta sul tappeto: esce dopo di lui.
  TEST_ASSERT_TRUE(bia_at_her_spot(room));
  touch(room, "to_hub");
  TEST_ASSERT_EQUAL_STRING("HUB", room.room()->name);
  tick();
  finish(room);

  passage(room, 436, 200, engine::Facing::Right);
  TEST_ASSERT_EQUAL_STRING("STATION", room.room()->name);
  tick();
  finish(room);
  TEST_ASSERT_EQUAL(1, flag(state, "seen_station_arrival"));
  TEST_ASSERT_TRUE(bia_at_her_spot(room));
  saved_in("STATION", "memory_1");
  // Schede: METTILE IN FILA, poi STUDYQUEST, LA PIOGGIA, IL BADGE (il disegno va in fondo da solo).
  const int cards[] = {0, 1, 2, 0};
  TEST_ASSERT_TRUE(room.run("station_cards"));
  finish(room, cards, 4);
  TEST_ASSERT_EQUAL(1, flag(state, "station_cards_done"));
  TEST_ASSERT_EQUAL(0, flag(state, "memory_2"));
  // Orologi: destra quattro volte AVANTI (le otto), sinistra cinque (le due), ognuno con LASCIA;
  // poi dal Clockkeeper CARICA GLI OROLOGI, GUARDA MEGLIO, SÌ.
  const int right_clock[] = {0, 0, 0, 0, 2};
  TEST_ASSERT_TRUE(room.run("station_clock_right"));
  finish(room, right_clock, 5);
  const int left_clock[] = {0, 0, 0, 0, 0, 2};
  TEST_ASSERT_TRUE(room.run("station_clock_left"));
  finish(room, left_clock, 6);
  TEST_ASSERT_EQUAL(0, flag(state, "memory_2"));
  const int wind[] = {0, 1, 0};
  TEST_ASSERT_TRUE(room.run("station_clockkeeper"));
  finish(room, wind, 3);
  TEST_ASSERT_EQUAL(1, flag(state, "memory_2"));
  TEST_ASSERT_EQUAL(1, flag(state, "cat_drawing"));
  TEST_ASSERT_EQUAL(1, flag(state, "saw_heart"));
  TEST_ASSERT_FALSE(bia_at_her_spot(room));
  saved_in("STATION", "memory_2");
  touch(room, "station_exit");
  TEST_ASSERT_EQUAL_STRING("HUB", room.room()->name);
  tick();
  finish(room);
  TEST_ASSERT_EQUAL(1, flag(state, "seen_hub_return_2"));

  passage(room, 436, 200, engine::Facing::Right);
  TEST_ASSERT_EQUAL_STRING("STATION", room.room()->name);
  passage(room, 240, 222, engine::Facing::Down);
  TEST_ASSERT_EQUAL(1, flag(state, "kuromi_kept"));
  saved_in("STATION", "kuromi_kept");
  touch(room, "to_hub");
  TEST_ASSERT_EQUAL_STRING("HUB", room.room()->name);
  tick();
  finish(room);

  passage(room, 176, 88, engine::Facing::Up);
  TEST_ASSERT_EQUAL_STRING("AULA", room.room()->name);
  tick();
  finish(room);
  TEST_ASSERT_TRUE(bia_at_her_spot(room));
  for (const char* desk : {"aula_desk_2L", "aula_desk_2R", "aula_desk_4R", "aula_desk_4L",
                           "aula_desk_1L", "aula_desk_1R", "aula_desk_3R", "aula_desk_3L"}) {
    TEST_ASSERT_TRUE(room.run(desk));
    finish(room);
  }
  TEST_ASSERT_TRUE(room.run("aula_desk_3R"));
  finish(room);
  TEST_ASSERT_EQUAL(1, flag(state, "memory_aula"));
  TEST_ASSERT_FALSE(bia_at_her_spot(room));
  saved_in("AULA", "memory_aula");
  touch(room, "to_hub");
  TEST_ASSERT_EQUAL_STRING("HUB", room.room()->name);
  passage(room, 240, 286, engine::Facing::Down);
  TEST_ASSERT_EQUAL_STRING("OBSERVER", room.room()->name);
  tick();
  finish(room);
  TEST_ASSERT_EQUAL(1, flag(state, "seen_observer_arrival"));
  TEST_ASSERT_TRUE(bia_at_her_spot(room));
  const struct { const char* label; int turns; } pipes[] = {
      {"observer_pipe_0_2", 2}, {"observer_pipe_0_3", 2}, {"observer_pipe_1_1", 2}, {"observer_pipe_1_2", 3},
      {"observer_pipe_1_3", 2}, {"observer_pipe_2_0", 2}, {"observer_pipe_2_1", 3}, {"observer_pipe_3_1", 2},
  };
  for (const auto& pipe : pipes) {
    for (int i = 0; i < pipe.turns; ++i) {
      TEST_ASSERT_TRUE(room.run(pipe.label));
      finish(room);
    }
  }
  TEST_ASSERT_EQUAL(1, flag(state, "observer_mana"));
  // RICOSTRUISCI, poi TOMMI, NAYRU, IL GATTO; poi il bacino.
  const int monitors[] = {0, 0, 2, 3, 0};
  TEST_ASSERT_TRUE(room.run("observer_monitors"));
  finish(room, monitors, 5);
  TEST_ASSERT_EQUAL(1, flag(state, "memory_3"));
  TEST_ASSERT_EQUAL(1, flag(state, "kiss_3"));
  TEST_ASSERT_FALSE(bia_at_her_spot(room));
  saved_in("OBSERVER", "memory_3");
  touch(room, "observer_exit");
  touch(room, "to_hub");
  TEST_ASSERT_EQUAL_STRING("HUB", room.room()->name);
  saved_in("HUB", "kiss_3");

  engine::GameState restored;
  engine::SavePoint where;
  TEST_ASSERT_TRUE(engine::load_game(restored, where));
  game::StoryRoom restarted(scenes, restored, synth);
  TEST_ASSERT_TRUE(restarted.start_in(where.room, where.spawn));
  scenes.start(&restarted);
  for (const char* memory : {"memory_1", "memory_2", "memory_3", "cat_drawing", "kiss_3"}) {
    TEST_ASSERT_EQUAL(1, flag(restored, memory));
  }
  TEST_ASSERT_EQUAL(1, flag(restored, "kuromi_kept"));
  game::NameEntryScene name_entry(scenes, restored, synth);
  game::BirthdayScene birthday(scenes);
  game::CompanionRoom companion(scenes, restored, synth, restarted);
  restarted.set_side_scenes(&name_entry, &birthday);
  restarted.set_companion(&companion);
  TEST_ASSERT_TRUE(restarted.run("hub_door"));
  const int answers[] = {0, 2, 1, 0, 0};  // apri, WTF, non ancora, sì, conferma
  int answered = 0;
  bool typed = false;
  bool saw_birthday = false;
  for (int i = 0; i < 30 * 600 && scenes.current() != &companion; ++i) {
    if (scenes.transitioning()) {
      tick();
    } else if (scenes.current() == &name_entry) {
      if (!typed) {
        tick(platform::BTN_A);  // A
        tick();
        for (int j = 0; j < 5; ++j) { tick(platform::BTN_DOWN); tick(); }
        for (int j = 0; j < 2; ++j) { tick(platform::BTN_RIGHT); tick(); }
        typed = true;
      }
      tick(platform::BTN_A);  // FATTO
      tick();
    } else if (scenes.current() == &birthday) {
      saw_birthday = true;
      tick(platform::BTN_A);
      tick();
    } else if (restarted.choice_menu().is_open()) {
      TEST_ASSERT_LESS_THAN(5, answered);
      const int target = answers[answered++];
      for (int j = 0; j < 4; ++j) tick(platform::BTN_LEFT | platform::BTN_UP);
      for (int j = 0; j < target; ++j) tick(platform::BTN_RIGHT | platform::BTN_DOWN);
      tick(platform::BTN_A);
    } else if (restarted.dialog().is_open()) {
      tick(restarted.dialog().page_complete() ? platform::BTN_A : platform::BTN_B);
    } else {
      tick();
    }
  }
  TEST_ASSERT_EQUAL(5, answered);
  TEST_ASSERT_TRUE(typed);
  TEST_ASSERT_TRUE(saw_birthday);
  TEST_ASSERT_EQUAL_PTR(&companion, scenes.current());
  TEST_ASSERT_EQUAL_STRING("A", restored.cat_name);
  for (const char* f : {"memory_1", "memory_2", "memory_3", "cat_drawing", "kuromi_kept",
                        "companion_unlocked", "story_completed"}) {
    TEST_ASSERT_EQUAL(1, flag(restored, f));
  }
  engine::GameState completed;
  TEST_ASSERT_TRUE(engine::load_game(completed, where));
  TEST_ASSERT_EQUAL_STRING("A", completed.cat_name);
  TEST_ASSERT_EQUAL(1, flag(completed, "story_completed"));
  TEST_ASSERT_EQUAL(1, flag(completed, "companion_unlocked"));
  TEST_ASSERT_EQUAL(1, flag(completed, "kuromi_kept"));
  TEST_ASSERT_EQUAL_STRING("HUB", where.room);

}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_passages_stay_locked_until_their_seals);
  RUN_TEST(test_boot_to_companion_with_kuromi_and_a_saved_restart);
  return UNITY_END();
}
