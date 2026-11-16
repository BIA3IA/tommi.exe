#include <unity.h>

#include <algorithm>
#include <array>
#include <vector>
#include <atomic>
#include <cstdlib>
#include <thread>

#include "engine/synth.h"
#include "generated/audio.h"
#include "platform/platform.h"
#include "platform/fake/fake_control.h"
#include "../support/audio_preview.h"

using engine::Sfx;
using engine::Synth;
using engine::Voice;
using engine::Waveform;

namespace {

bool silent(const uint8_t* samples, size_t count) {
  return std::all_of(samples, samples + count, [](uint8_t value) { return value == 128; });
}

Sfx sustained(Waveform waveform = Waveform::Pulse) {
  Sfx sound;
  sound.waveform = waveform;
  sound.tone = {440, 440, 500, 0, 0, 127, 50};
  return sound;
}

}  // namespace

void setUp() { platform::audio_end(); }
void tearDown() { platform::audio_end(); }

void test_idle_and_fake_backend_are_silent() {
  Synth synth;
  std::array<uint8_t, 512> samples{};
  platform::fake::pull_audio(samples.data(), samples.size());
  TEST_ASSERT_TRUE(silent(samples.data(), samples.size()));
  TEST_ASSERT_TRUE(synth.begin());
  TEST_ASSERT_FALSE(synth.begin());
  TEST_ASSERT_EQUAL_UINT32(Synth::kSampleRate, platform::fake::audio_sample_rate());
  platform::fake::pull_audio(samples.data(), samples.size());
  TEST_ASSERT_TRUE(silent(samples.data(), samples.size()));
}

void test_blip_sounds_then_decays_to_silence() {
  Synth synth;
  TEST_ASSERT_TRUE(synth.begin());
  TEST_ASSERT_TRUE(synth.blip(gen::audio::voice_bia));
  std::array<uint8_t, 1024> samples{};
  platform::fake::pull_audio(samples.data(), samples.size());
  TEST_ASSERT_FALSE(silent(samples.data(), 200));
  TEST_ASSERT_TRUE(silent(samples.data() + 470, samples.size() - 470));
  int early_peak = 0;
  int late_peak = 0;
  for (size_t i = 100; i < 180; ++i) early_peak = std::max(early_peak, std::abs(samples[i] - 128));
  for (size_t i = 380; i < 460; ++i) late_peak = std::max(late_peak, std::abs(samples[i] - 128));
  TEST_ASSERT_GREATER_THAN(late_peak, early_peak);
}

void test_mute_advances_envelope_and_unmute_restores_sound() {
  Synth synth;
  std::array<uint8_t, 1024> samples{};
  TEST_ASSERT_TRUE(synth.set_muted(true));
  TEST_ASSERT_TRUE(synth.blip(Voice{}));
  synth.fill(samples.data(), samples.size());
  TEST_ASSERT_TRUE(silent(samples.data(), samples.size()));
  TEST_ASSERT_TRUE(synth.set_muted(false));
  synth.fill(samples.data(), samples.size());
  TEST_ASSERT_TRUE(silent(samples.data(), samples.size()));
  TEST_ASSERT_TRUE(synth.play(sustained()));
  synth.fill(samples.data(), samples.size());
  TEST_ASSERT_FALSE(silent(samples.data(), samples.size()));
  TEST_ASSERT_TRUE(synth.stop_all());
  synth.fill(samples.data(), samples.size());
  TEST_ASSERT_TRUE(silent(samples.data(), samples.size()));
}

void test_queue_capacity_order_and_wraparound() {
  Synth synth;
  uint8_t sample = 0;
  for (unsigned round = 0; round < 200; ++round) {
    for (unsigned i = 0; i < Synth::kQueueCapacity - 1; ++i) {
      TEST_ASSERT_TRUE(synth.stop_all());
    }
    TEST_ASSERT_TRUE(synth.play(sustained()));
    TEST_ASSERT_FALSE(synth.stop_all());
    synth.fill(&sample, 1);
    TEST_ASSERT_EQUAL_UINT8(255, sample);
  }
  TEST_ASSERT_TRUE(synth.stop_all());
  synth.fill(&sample, 1);
  TEST_ASSERT_EQUAL_UINT8(128, sample);
}

void test_producer_and_consumer_run_on_separate_threads() {
  Synth synth;
  std::atomic<bool> done{false};
  std::thread producer([&] {
    for (unsigned i = 0; i < 20000; ++i) {
      while (!synth.play(sustained())) std::this_thread::yield();
      while (!synth.stop_all()) std::this_thread::yield();
    }
    done.store(true, std::memory_order_release);
  });
  std::array<uint8_t, 16> samples{};
  while (!done.load(std::memory_order_acquire)) synth.fill(samples.data(), samples.size());
  producer.join();
  synth.fill(samples.data(), samples.size());
  TEST_ASSERT_TRUE(silent(samples.data(), samples.size()));
}

void test_mixer_clamps_both_extremes_instead_of_wrapping() {
  Synth synth;
  Voice voice;
  voice.tone = sustained().tone;
  voice.variation_hz = 0;
  TEST_ASSERT_TRUE(synth.blip(voice));
  TEST_ASSERT_TRUE(synth.play(sustained()));
  std::array<uint8_t, 100> samples{};
  synth.fill(samples.data(), samples.size());
  TEST_ASSERT_EQUAL_UINT8(255, samples[0]);
  TEST_ASSERT_EQUAL_UINT8(0, samples[20]);
}

void test_blips_leave_other_three_channels_running() {
  for (Waveform waveform : {Waveform::Pulse, Waveform::Triangle, Waveform::Noise}) {
    Synth with_blip;
    Synth reference;
    TEST_ASSERT_TRUE(with_blip.play(sustained(waveform)));
    TEST_ASSERT_TRUE(reference.play(sustained(waveform)));
    TEST_ASSERT_TRUE(with_blip.blip(Voice{}));
    std::array<uint8_t, 800> first{}, second{};
    with_blip.fill(first.data(), first.size());
    reference.fill(second.data(), second.size());
    TEST_ASSERT_EQUAL_UINT8_ARRAY(second.data() + 670, first.data() + 670, first.size() - 670);
    TEST_ASSERT_FALSE(silent(first.data() + 670, first.size() - 670));
  }
}

void test_fixed_seed_is_deterministic_and_pitch_varies() {
  Synth a(12345), b(12345), other(67890);
  bool different = false;
  std::array<uint8_t, 700> first{}, second{}, third{};
  for (unsigned i = 0; i < 10; ++i) {
    TEST_ASSERT_TRUE(a.blip(gen::audio::voice_bia));
    TEST_ASSERT_TRUE(b.blip(gen::audio::voice_bia));
    TEST_ASSERT_TRUE(other.blip(gen::audio::voice_bia));
    a.fill(first.data(), first.size());
    b.fill(second.data(), second.size());
    other.fill(third.data(), third.size());
    TEST_ASSERT_EQUAL_UINT8_ARRAY(first.data(), second.data(), first.size());
    different |= first != third;
  }
  TEST_ASSERT_TRUE(different);
}

void test_triangle_voice_keeps_music_audible_and_uses_its_own_channel() {
  constexpr engine::MusicNote notes[] = {{262, 500}};
  const engine::Music track{notes, 1, 12};
  Voice voice;
  voice.waveform = Waveform::Triangle;
  voice.variation_hz = 0;
  voice.tone = {330, 330, 28, 5, 20, 24, 50};
  Sfx effect{Waveform::Triangle, voice.tone};
  Synth together, music_only, voice_only, effect_only;
  TEST_ASSERT_TRUE(together.play_music(&track));
  TEST_ASSERT_TRUE(music_only.play_music(&track));
  TEST_ASSERT_TRUE(together.blip(voice));
  TEST_ASSERT_TRUE(voice_only.blip(voice));
  TEST_ASSERT_TRUE(effect_only.play(effect));
  std::array<uint8_t, 1000> mixed{}, music{}, spoken{}, triangle{};
  together.fill(mixed.data(), mixed.size());
  music_only.fill(music.data(), music.size());
  voice_only.fill(spoken.data(), spoken.size());
  effect_only.fill(triangle.data(), triangle.size());
  TEST_ASSERT_EQUAL_UINT8_ARRAY(triangle.data(), spoken.data(), spoken.size());
  TEST_ASSERT_FALSE(silent(spoken.data(), 300));
  for (size_t i = 0; i < mixed.size(); ++i) {
    TEST_ASSERT_EQUAL_INT(music[i] + spoken[i] - 128, mixed[i]);
  }
  voice.waveform = Waveform::Noise;
  TEST_ASSERT_FALSE(together.blip(voice));
}

void test_chunk_size_does_not_change_audio() {
  Synth whole, split;
  std::array<uint8_t, 1000> a{}, b{};
  TEST_ASSERT_TRUE(whole.play(gen::audio::sfx_door));
  TEST_ASSERT_TRUE(split.play(gen::audio::sfx_door));
  whole.fill(a.data(), a.size());
  for (size_t i = 0; i < b.size(); i += 10) split.fill(b.data() + i, 10);
  TEST_ASSERT_EQUAL_UINT8_ARRAY(a.data(), b.data(), a.size());
}

void test_generated_lookup_and_all_effects_finish() {
  TEST_ASSERT_EQUAL_PTR(&gen::audio::voice_bia, gen::audio::find_voice("bia"));
  TEST_ASSERT_NULL(gen::audio::find_voice("missing"));
  TEST_ASSERT_NULL(gen::audio::find_sfx(nullptr));
  for (size_t i = 0; i < gen::audio::kSfxCount; ++i) {
    Synth synth;
    TEST_ASSERT_EQUAL_PTR(gen::audio::kSfx[i].sfx, gen::audio::find_sfx(gen::audio::kSfx[i].name));
    TEST_ASSERT_TRUE(synth.play(*gen::audio::kSfx[i].sfx));
    // Dopo la durata dichiarata dell'effetto deve esserci solo silenzio.
    const size_t sounding = gen::audio::kSfx[i].sfx->tone.duration_ms * Synth::kSampleRate / 1000;
    std::vector<uint8_t> samples(sounding + 1000);
    synth.fill(samples.data(), samples.size());
    TEST_ASSERT_FALSE(silent(samples.data(), 200));
    TEST_ASSERT_TRUE(silent(samples.data() + sounding, 1000));
  }
}

// Contratto di mix degli asset: persino i picchi simultanei restano sotto il clamp.
void test_asset_mix_has_headroom_for_every_channel() {
  int voice_peak = 0;
  int pulse_peak = 0;
  int triangle_peak = 0;
  int noise_peak = 0;
  int music_peak = 0;
  for (size_t i = 0; i < gen::audio::kVoiceCount; ++i) {
    voice_peak = std::max<int>(voice_peak, gen::audio::kVoices[i].voice->tone.volume);
  }
  for (size_t i = 0; i < gen::audio::kSfxCount; ++i) {
    const auto& sound = *gen::audio::kSfx[i].sfx;
    int& peak = sound.waveform == Waveform::Pulse ? pulse_peak :
                sound.waveform == Waveform::Triangle ? triangle_peak : noise_peak;
    peak = std::max<int>(peak, sound.tone.volume);
  }
  for (size_t i = 0; i < gen::audio::kMusicCount; ++i) {
    music_peak = std::max<int>(music_peak, gen::audio::kMusic[i].music->volume);
  }
  TEST_ASSERT_LESS_THAN(127, voice_peak + pulse_peak + noise_peak + std::max(triangle_peak, music_peak));
}

void test_dump_effect_samples() {
  const char* dir = std::getenv("TOMMI_FRAMES");
  if (!dir) TEST_IGNORE_MESSAGE("TOMMI_FRAMES non impostata");
  for (size_t i = 0; i < gen::audio::kSfxCount; ++i) {
    const auto& named = gen::audio::kSfx[i];
    Synth synth;
    std::vector<uint8_t> audio;
    // Tre ripetizioni per valutare anche gli effetti usati spesso nei menu.
    for (int repeat = 0; repeat < 3; ++repeat) {
      TEST_ASSERT_TRUE(synth.play(*named.sfx));
      audio_preview::append(synth, audio, (named.sfx->tone.duration_ms + 350) * Synth::kSampleRate / 1000);
    }
    audio_preview::write(dir, std::string("effetto_") + named.name, audio);
  }
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_idle_and_fake_backend_are_silent);
  RUN_TEST(test_blip_sounds_then_decays_to_silence);
  RUN_TEST(test_mute_advances_envelope_and_unmute_restores_sound);
  RUN_TEST(test_queue_capacity_order_and_wraparound);
  RUN_TEST(test_producer_and_consumer_run_on_separate_threads);
  RUN_TEST(test_mixer_clamps_both_extremes_instead_of_wrapping);
  RUN_TEST(test_blips_leave_other_three_channels_running);
  RUN_TEST(test_fixed_seed_is_deterministic_and_pitch_varies);
  RUN_TEST(test_triangle_voice_keeps_music_audible_and_uses_its_own_channel);
  RUN_TEST(test_chunk_size_does_not_change_audio);
  RUN_TEST(test_generated_lookup_and_all_effects_finish);
  RUN_TEST(test_asset_mix_has_headroom_for_every_channel);
  RUN_TEST(test_dump_effect_samples);
  return UNITY_END();
}
