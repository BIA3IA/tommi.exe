#include <unity.h>

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <vector>

#include "engine/synth.h"
#include "game/music_tracks.h"
#include "generated/audio.h"

using engine::Music;
using engine::MusicNote;
using engine::Synth;

namespace {
constexpr MusicNote kNotes[] = {{440, 40}, {660, 40}};
constexpr Music kTrack{kNotes, 2, 24};
constexpr MusicNote kOtherNotes[] = {{330, 80}, {0, 40}};
constexpr Music kOther{kOtherNotes, 2, 20};

bool silent(const uint8_t* samples, std::size_t count) {
  return std::all_of(samples, samples + count, [](uint8_t value) { return value == 128; });
}
}  // namespace

void setUp() {}
void tearDown() {}

void test_music_loops_at_note_boundaries() {
  Synth synth;
  std::array<uint8_t, 882 * 3> samples{};
  TEST_ASSERT_TRUE(synth.play_music(&kTrack));
  synth.fill(samples.data(), samples.size());
  TEST_ASSERT_FALSE(silent(samples.data(), samples.size()));
  TEST_ASSERT_EQUAL_UINT8_ARRAY(samples.data() + 882, samples.data() + 1764, 882);
}

void test_repeated_track_and_chunk_sizes_preserve_the_timeline() {
  Synth whole, split;
  std::array<uint8_t, 3000> a{}, b{};
  TEST_ASSERT_TRUE(whole.play_music(&kTrack));
  TEST_ASSERT_TRUE(split.play_music(&kTrack));
  whole.fill(a.data(), a.size());
  split.fill(b.data(), 1000);
  TEST_ASSERT_TRUE(split.play_music(&kTrack));
  for (std::size_t i = 1000; i < b.size(); i += 10) split.fill(b.data() + i, 10);
  TEST_ASSERT_EQUAL_UINT8_ARRAY(a.data(), b.data(), a.size());
}

void test_muting_music_keeps_its_place() {
  Synth reference, muted;
  std::array<uint8_t, 700> a{}, b{};
  TEST_ASSERT_TRUE(reference.play_music(&kTrack));
  TEST_ASSERT_TRUE(muted.play_music(&kTrack));
  TEST_ASSERT_TRUE(muted.set_muted(true));
  reference.fill(a.data(), a.size());
  muted.fill(b.data(), b.size());
  TEST_ASSERT_TRUE(silent(b.data(), b.size()));
  TEST_ASSERT_TRUE(muted.set_muted(false));
  reference.fill(a.data(), a.size());
  muted.fill(b.data(), b.size());
  TEST_ASSERT_EQUAL_UINT8_ARRAY(a.data(), b.data(), a.size());
}

void test_switching_and_stopping_music_leave_effects_running() {
  Synth synth, reference;
  std::array<uint8_t, 1024> samples{}, expected{};
  TEST_ASSERT_TRUE(synth.play_music(&kTrack));
  synth.fill(samples.data(), samples.size());
  TEST_ASSERT_TRUE(synth.play_music(&kOther));
  synth.fill(samples.data(), samples.size());
  TEST_ASSERT_FALSE(silent(samples.data(), samples.size()));
  engine::Sfx effect;
  effect.tone = {500, 500, 500, 0, 0, 25, 50};
  TEST_ASSERT_TRUE(synth.play(effect));
  TEST_ASSERT_TRUE(reference.play(effect));
  TEST_ASSERT_TRUE(synth.play_music(nullptr));
  synth.fill(samples.data(), samples.size());
  reference.fill(expected.data(), expected.size());
  TEST_ASSERT_EQUAL_UINT8_ARRAY(expected.data() + 200, samples.data() + 200, samples.size() - 200);
  TEST_ASSERT_FALSE(silent(samples.data() + 200, samples.size() - 200));
  TEST_ASSERT_TRUE(synth.stop_all());
  synth.fill(samples.data(), samples.size());
  TEST_ASSERT_TRUE(silent(samples.data(), samples.size()));
}

void test_triangle_effect_temporarily_ducks_music_without_restarting_it() {
  Synth music, effect_only, reference;
  std::array<uint8_t, 1500> a{}, b{}, expected{};
  TEST_ASSERT_TRUE(music.play_music(&kTrack));
  TEST_ASSERT_TRUE(reference.play_music(&kTrack));
  engine::Sfx effect;
  effect.waveform = engine::Waveform::Triangle;
  effect.tone = {500, 500, 40, 0, 0, 30, 50};
  TEST_ASSERT_TRUE(music.play(effect));
  TEST_ASSERT_TRUE(effect_only.play(effect));
  music.fill(a.data(), a.size());
  effect_only.fill(b.data(), b.size());
  reference.fill(expected.data(), expected.size());
  TEST_ASSERT_EQUAL_UINT8_ARRAY(b.data(), a.data(), 441);
  TEST_ASSERT_EQUAL_UINT8_ARRAY(expected.data() + 441, a.data() + 441, a.size() - 441);
}

void test_rest_notes_stop_only_the_melody() {
  constexpr MusicNote notes[] = {{440, 40}, {0, 40}};
  const Music track{notes, 2, 24};
  Synth synth;
  std::array<uint8_t, 882> samples{};
  TEST_ASSERT_TRUE(synth.play_music(&track));
  synth.fill(samples.data(), samples.size());
  TEST_ASSERT_FALSE(silent(samples.data(), 441));
  TEST_ASSERT_TRUE(silent(samples.data() + 441, 441));
}

void test_generated_music_registry_and_invalid_scores() {
  for (const char* name : {"calm", "library", "station", "aula", "observer"}) {
    const auto* track = game::find_music(name);
    TEST_ASSERT_NOT_NULL(track);
    Synth synth;
    TEST_ASSERT_TRUE(synth.play_music(track));
    std::array<uint8_t, 2000> samples{};
    synth.fill(samples.data(), samples.size());
    TEST_ASSERT_FALSE(silent(samples.data(), samples.size()));
  }
  TEST_ASSERT_NULL(game::find_music(nullptr));
  TEST_ASSERT_NULL(game::find_music("missing"));
  constexpr MusicNote bad_notes[] = {{440, 0}};
  const Music bad{bad_notes, 1, 20};
  const Music empty{nullptr, 0, 20};
  Synth synth;
  TEST_ASSERT_FALSE(synth.play_music(&bad));
  TEST_ASSERT_FALSE(synth.play_music(&empty));
}

// Con TOMMI_FRAMES=<cartella> scrive un WAV per brano: due giri, per sentire anche la ripresa del loop.
void test_dump_music_samples() {
  const char* dir = std::getenv("TOMMI_FRAMES");
  if (!dir) TEST_IGNORE_MESSAGE("TOMMI_FRAMES non impostata");
  for (std::size_t t = 0; t < gen::audio::kMusicCount; ++t) {
    const Music& track = *gen::audio::kMusic[t].music;
    uint32_t loop_ms = 0;
    for (std::size_t i = 0; i < track.count; ++i) loop_ms += track.notes[i].duration_ms;
    std::vector<uint8_t> audio(static_cast<std::size_t>(loop_ms) * 2 * Synth::kSampleRate / 1000);
    Synth synth;
    TEST_ASSERT_TRUE(synth.play_music(&track));
    synth.fill(audio.data(), audio.size());
    char path[256];
    std::snprintf(path, sizeof(path), "%s/musica_%s.wav", dir, gen::audio::kMusic[t].name);
    FILE* f = std::fopen(path, "wb");
    if (!f) continue;
    const uint32_t rate = Synth::kSampleRate, data = audio.size(), riff = 36 + data, fmt_size = 16;
    const uint16_t pcm = 1, channels = 1, block = 1, bits = 8;
    std::fwrite("RIFF", 1, 4, f); std::fwrite(&riff, 4, 1, f); std::fwrite("WAVEfmt ", 1, 8, f);
    std::fwrite(&fmt_size, 4, 1, f); std::fwrite(&pcm, 2, 1, f); std::fwrite(&channels, 2, 1, f);
    std::fwrite(&rate, 4, 1, f); std::fwrite(&rate, 4, 1, f); std::fwrite(&block, 2, 1, f);
    std::fwrite(&bits, 2, 1, f); std::fwrite("data", 1, 4, f); std::fwrite(&data, 4, 1, f);
    std::fwrite(audio.data(), 1, audio.size(), f);
    std::fclose(f);
  }
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_music_loops_at_note_boundaries);
  RUN_TEST(test_repeated_track_and_chunk_sizes_preserve_the_timeline);
  RUN_TEST(test_muting_music_keeps_its_place);
  RUN_TEST(test_switching_and_stopping_music_leave_effects_running);
  RUN_TEST(test_triangle_effect_temporarily_ducks_music_without_restarting_it);
  RUN_TEST(test_rest_notes_stop_only_the_melody);
  RUN_TEST(test_generated_music_registry_and_invalid_scores);
  RUN_TEST(test_dump_music_samples);
  return UNITY_END();
}
