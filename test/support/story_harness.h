#pragma once

// Giocatore automatico per i test della storia: chiude i dialoghi, risponde alle scelte,
// salva le schermate.

#include <unity.h>

#include <cstdio>
#include <cstring>

#include "engine/game_state.h"
#include "engine/synth.h"
#include "frame_harness.h"
#include "game/story_room.h"
#include "platform/fake/fake_control.h"

namespace harness {

namespace fake = platform::fake;

inline engine::SceneManager scenes;
inline engine::Synth synth;
inline engine::Input input;
inline uint32_t now = 0;

inline void tick(uint8_t buttons = 0) {
  fake::set_buttons(buttons);
  for (int ms = 0; ms < 33; ++ms) input.poll(++now);
  fake::set_buttons(0);
  for (int ms = 0; ms < 10; ++ms) input.poll(++now);
  input.update();
  scenes.update(input);
}

// Come tick(), ma i tasti restano giù durante l'update: per camminare serve held(), non pressed().
inline void hold(uint8_t buttons) {
  fake::set_buttons(buttons);
  for (int ms = 0; ms < 33; ++ms) input.poll(++now);
  input.update();
  scenes.update(input);
}

// Come tick(), ma con il pennino appoggiato in (x, y).
inline void tap(int x, int y) {
  fake::set_touch(true, x, y);
  for (int ms = 0; ms < 33; ++ms) input.poll(++now);
  fake::set_touch(false);
  // Uno stacco vale solo dopo kTouchReleaseMs: come un dito vero tra un tocco e l'altro.
  for (uint32_t ms = 0; ms <= engine::Input::kTouchReleaseMs; ++ms) input.poll(++now);
  input.update();
  scenes.update(input);
}

inline int flag(const engine::GameState& state, const char* name) {
  for (std::size_t i = 0; i < gen::story::kFlagCount; ++i) {
    if (std::strcmp(gen::story::kFlagNames[i].name, name) == 0) return state.flags[gen::story::kFlagNames[i].id];
  }
  TEST_FAIL_MESSAGE(name);
  return -1;
}

// Gioca da solo: chiude i dialoghi, risponde alle scelte con `answers` (indici), si ferma
// quando lo script finisce. Restituisce i tick usati.
inline int play(game::StoryRoom& room, const int* answers, int answer_count, const char* shot_prefix = nullptr) {
  int answered = 0;
  for (int t = 0; t < 30 * 120; ++t) {
    if (room.choice_menu().is_open()) {
      if (shot_prefix && answered == 0) {
        char name[64];
        std::snprintf(name, sizeof(name), "%s_choice", shot_prefix);
        snapshot(room, name);
      }
      const int target = answered < answer_count ? answers[answered] : 0;
      for (int i = 0; i < 4; ++i) tick(platform::BTN_LEFT | platform::BTN_UP);
      for (int i = 0; i < target; ++i) tick(platform::BTN_RIGHT | platform::BTN_DOWN);
      TEST_ASSERT_EQUAL_MESSAGE(target, room.choice_menu().selected(), "opzione inesistente");
      tick(platform::BTN_A);
      ++answered;
    } else if (room.dialog().is_open()) {
      tick(room.dialog().page_complete() ? platform::BTN_A : platform::BTN_B);
    } else if (!room.script_running()) {
      TEST_ASSERT_GREATER_OR_EQUAL_MESSAGE(answer_count, answered, "risposte non usate");
      return t;
    } else {
      tick();
    }
  }
  return -1;
}

inline int counter(const engine::GameState& state, const char* name) {
  for (std::size_t i = 0; i < gen::story::kCounterCount; ++i) {
    if (std::strcmp(gen::story::kCounterNames[i].name, name) == 0) return state.counters[gen::story::kCounterNames[i].id];
  }
  TEST_FAIL_MESSAGE(name);
  return -1;
}

// Accende un flag o imposta un contatore della storia, cercandolo per nome.
inline void set(engine::GameState& state, const char* name, int value = 1) {
  for (std::size_t i = 0; i < gen::story::kFlagCount; ++i) {
    if (std::strcmp(gen::story::kFlagNames[i].name, name) == 0) {
      state.flags[gen::story::kFlagNames[i].id] = value;
      return;
    }
  }
  for (std::size_t i = 0; i < gen::story::kCounterCount; ++i) {
    if (std::strcmp(gen::story::kCounterNames[i].name, name) == 0) {
      state.counters[gen::story::kCounterNames[i].id] = value;
      return;
    }
  }
  TEST_FAIL_MESSAGE(name);
}

inline bool solid_at(const gen::map::Room& map, int x, int y) {
  if (map.solid[(y / 32) * gen::map::kWidth + x / 32]) return true;
  for (int i = 0; i < map.object_count; ++i) {
    const auto& o = map.objects[i];
    if (o.kind == gen::map::Kind::Wall && x >= o.x && x < o.x + o.w && y >= o.y && y < o.y + o.h) return true;
  }
  return false;
}

}  // namespace harness
