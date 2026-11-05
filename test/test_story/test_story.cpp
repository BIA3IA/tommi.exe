#include <unity.h>

#include <cstdio>
#include <cstdlib>

#include "generated/audio.h"
#include "../support/story_harness.h"

using namespace harness;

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
