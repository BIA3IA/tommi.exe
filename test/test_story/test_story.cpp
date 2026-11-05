#include <unity.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "engine/game_state.h"
#include "engine/synth.h"
#include "generated/audio.h"
#include "game/story_room.h"
#include "platform/fake/fake_control.h"

namespace fake = platform::fake;

namespace {

engine::SceneManager scenes;
engine::Synth synth;
engine::Input input;
uint32_t now = 0;

void tick(uint8_t buttons = 0) {
  fake::set_buttons(buttons);
  for (int ms = 0; ms < 33; ++ms) input.poll(++now);
  fake::set_buttons(0);
  for (int ms = 0; ms < 10; ++ms) input.poll(++now);
  input.update();
  scenes.update(input);
}

int flag(const engine::GameState& state, const char* name) {
  for (std::size_t i = 0; i < gen::story::kFlagCount; ++i) {
    if (std::strcmp(gen::story::kFlagNames[i].name, name) == 0) return state.flags[gen::story::kFlagNames[i].id];
  }
  TEST_FAIL_MESSAGE(name);
  return -1;
}

// Con TOMMI_FRAMES=<cartella> salva lo schermo come PPM: serve per guardare le scene senza finestra.
void snapshot(engine::Scene& scene, const char* name) {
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
int play(game::StoryRoom& room, const int* answers, int answer_count, const char* shot_prefix = nullptr) {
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

}  // namespace

void setUp() { input = engine::Input(); }
void tearDown() {}

void test_boot_the_second_no_reaches_the_hub() {
  engine::GameState state;
  game::StoryRoom room(scenes, state, synth);
  room.start_in("VOID", "center");
  scenes.start(&room);
  TEST_ASSERT_TRUE(room.run("boot"));

  const int no = 1;
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, &no, 1, "boot"));
  TEST_ASSERT_EQUAL_STRING("HUB", room.room()->name);
  TEST_ASSERT_TRUE(room.player().visible);
  snapshot(room, "boot_hub");
}

void test_boot_the_other_no_also_reaches_the_hub() {
  engine::GameState state;
  game::StoryRoom room(scenes, state, synth);
  room.start_in("VOID", "center");
  scenes.start(&room);
  room.run("boot");
  const int first_no = 0;
  TEST_ASSERT_GREATER_OR_EQUAL(0, play(room, &first_no, 1));
  TEST_ASSERT_EQUAL_STRING("HUB", room.room()->name);
}

void test_bia_kiss_can_be_postponed_and_accepted_later() {
  engine::GameState state;
  game::StoryRoom room(scenes, state, synth);
  room.start_in("HUB", "start");
  scenes.start(&room);

  const int not_now = 1;
  room.run("bia_hub");
  play(room, &not_now, 1);
  TEST_ASSERT_EQUAL(1, flag(state, "bia_met"));
  TEST_ASSERT_EQUAL(0, flag(state, "kiss_1"));

  const int yes = 0;
  room.run("bia_hub");
  play(room, &yes, 1, "bia");
  TEST_ASSERT_EQUAL(1, flag(state, "kiss_1"));
}

void test_dialogue_letters_make_the_speaker_blip() {
  engine::GameState state;
  game::StoryRoom room(scenes, state, synth);
  room.start_in("HUB", "start");
  scenes.start(&room);
  uint8_t samples[512];
  synth.fill(samples, sizeof(samples));  // svuota quello che è rimasto dai test prima

  room.run("hub_door");
  bool heard = false;
  for (int t = 0; t < 30 && !heard; ++t) {
    tick();
    synth.fill(samples, sizeof(samples));
    for (uint8_t v : samples) heard |= v != 128;
  }
  TEST_ASSERT_TRUE_MESSAGE(heard, "le lettere del dialogo non hanno prodotto suono");
}

// Con TOMMI_FRAMES=<cartella> scrive un WAV per ogni voce: una frase al ritmo dei dialoghi.
void test_dump_voice_samples() {
  const char* dir = std::getenv("TOMMI_FRAMES");
  if (!dir) TEST_IGNORE_MESSAGE("TOMMI_FRAMES non impostata");
  const char* phrase = "Oh, eccoti. Ciao amore! Vuoi un bacino?";
  const int per_tick = engine::Synth::kSampleRate / 30;
  static uint8_t audio[engine::Synth::kSampleRate * 4];
  for (std::size_t v = 0; v < gen::audio::kVoiceCount; ++v) {
    engine::Synth voice_synth;
    const engine::Voice& voice = *gen::audio::kVoices[v].voice;
    int length = 0;
    int letters = 0;
    for (const char* c = phrase; *c && length + per_tick * 10 < static_cast<int>(sizeof(audio)); ++c) {
      const bool sounding = (*c >= 'a' && *c <= 'z') || (*c >= 'A' && *c <= 'Z');
      if (sounding && letters++ % voice.every == 0) voice_synth.blip(voice);
      const int ticks = (*c == '.' || *c == '!' || *c == '?') ? 10 : (*c == ',' ? 5 : 1);
      voice_synth.fill(audio + length, per_tick * ticks);
      length += per_tick * ticks;
    }
    char path[256];
    std::snprintf(path, sizeof(path), "%s/voce_%s.wav", dir, gen::audio::kVoices[v].name);
    FILE* f = std::fopen(path, "wb");
    if (!f) continue;
    const uint32_t rate = engine::Synth::kSampleRate, data = length, riff = 36 + data, fmt_size = 16;
    const uint16_t pcm = 1, channels = 1, block = 1, bits = 8;
    std::fwrite("RIFF", 1, 4, f); std::fwrite(&riff, 4, 1, f); std::fwrite("WAVEfmt ", 1, 8, f);
    std::fwrite(&fmt_size, 4, 1, f); std::fwrite(&pcm, 2, 1, f); std::fwrite(&channels, 2, 1, f);
    std::fwrite(&rate, 4, 1, f); std::fwrite(&rate, 4, 1, f); std::fwrite(&block, 2, 1, f);
    std::fwrite(&bits, 2, 1, f); std::fwrite("data", 1, 4, f); std::fwrite(&data, 4, 1, f);
    std::fwrite(audio, 1, length, f);
    std::fclose(f);
  }
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_boot_the_second_no_reaches_the_hub);
  RUN_TEST(test_boot_the_other_no_also_reaches_the_hub);
  RUN_TEST(test_bia_kiss_can_be_postponed_and_accepted_later);
  RUN_TEST(test_dialogue_letters_make_the_speaker_blip);
  RUN_TEST(test_dump_voice_samples);
  return UNITY_END();
}
