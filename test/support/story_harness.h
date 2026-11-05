#pragma once

// Giocatore automatico per i test della storia: chiude i dialoghi, risponde alle scelte,
// salva le schermate. Uso: #include "../support/story_harness.h" e poi using namespace harness;

#include <unity.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "engine/game_state.h"
#include "engine/synth.h"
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

inline int flag(const engine::GameState& state, const char* name) {
  for (std::size_t i = 0; i < gen::story::kFlagCount; ++i) {
    if (std::strcmp(gen::story::kFlagNames[i].name, name) == 0) return state.flags[gen::story::kFlagNames[i].id];
  }
  TEST_FAIL_MESSAGE(name);
  return -1;
}

// Con TOMMI_FRAMES=<cartella> salva lo schermo come PPM: serve per guardare le scene senza finestra.
inline void snapshot(engine::Scene& scene, const char* name) {
  const char* dir = std::getenv("TOMMI_FRAMES");
  if (!dir) return;
  char path[256];
  std::snprintf(path, sizeof(path), "%s/%s.ppm", dir, name);
  FILE* f = std::fopen(path, "wb");
  if (!f) return;
  std::fprintf(f, "P6\n%d %d\n255\n", engine::Canvas::kWidth, engine::Canvas::kHeight);
  LGFX_Sprite band;
  band.setColorDepth(16);
  band.createSprite(engine::Canvas::kWidth, 32);
  for (int top = 0; top < engine::Canvas::kHeight; top += 32) {
    engine::Canvas canvas(band, top);
    scene.draw(canvas);
    for (int y = top; y < top + 32; ++y) {
      const uint16_t* row = canvas.row(y);
      for (int x = 0; x < engine::Canvas::kWidth; ++x) {
        const uint16_t v = static_cast<uint16_t>((row[x] >> 8) | (row[x] << 8));
        const unsigned char rgb[3] = {static_cast<unsigned char>((v >> 11) << 3),
                                      static_cast<unsigned char>(((v >> 5) & 0x3F) << 2),
                                      static_cast<unsigned char>((v & 0x1F) << 3)};
        std::fwrite(rgb, 1, 3, f);
      }
    }
  }
  std::fclose(f);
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
      tick(platform::BTN_A);
      ++answered;
    } else if (room.dialog().is_open()) {
      tick(room.dialog().page_complete() ? platform::BTN_A : platform::BTN_B);
    } else if (!room.script_running()) {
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

}  // namespace harness
