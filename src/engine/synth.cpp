#include "synth.h"

#include <algorithm>

#include "../platform/platform.h"

namespace engine {
namespace {

constexpr uint32_t kMusicFadeSamples = Synth::kSampleRate / 100;

static_assert(std::atomic<uint32_t>::is_always_lock_free, "La coda audio richiede atomiche lock-free");

uint32_t samples_for(uint16_t ms) {
  return static_cast<uint32_t>(ms) * Synth::kSampleRate / 1000;
}

uint32_t next_random(uint32_t value) {
  value ^= value << 13;
  value ^= value >> 17;
  value ^= value << 5;
  return value;
}

}  // namespace

Synth::~Synth() {
  if (begun_) platform::audio_end();
}

bool Synth::begin() {
  if (begun_) return false;
  begun_ = platform::audio_begin(kSampleRate, audio_fill, this);
  return begun_;
}

void Synth::audio_fill(void* context, uint8_t* samples, size_t count) {
  static_cast<Synth*>(context)->fill(samples, count);
}

bool Synth::enqueue(const Command& command) {
  const uint32_t write = write_.load(std::memory_order_relaxed);
  if (write - read_.load(std::memory_order_acquire) == kQueueCapacity) return false;
  queue_[write % kQueueCapacity] = command;
  write_.store(write + 1, std::memory_order_release);
  return true;
}

bool Synth::blip(const Voice& voice) {
  if (voice.waveform != Waveform::Pulse && voice.waveform != Waveform::Triangle) return false;
  Command command;
  command.action = Action::Note;
  command.sound.waveform = voice.waveform;
  command.sound.tone = voice.tone;
  Tone& tone = command.sound.tone;
  const uint32_t random = next_random(random_);
  const int variation = std::min<int>(voice.variation_hz, 1000);
  const int offset = static_cast<int>(random % (2 * variation + 1)) - variation;
  tone.frequency_hz = std::clamp<int>(tone.frequency_hz + offset, 20, 5000);
  tone.end_frequency_hz = tone.frequency_hz;
  tone.duration_ms = std::clamp<int>(tone.duration_ms, 20, 60);
  if (!enqueue(command)) return false;
  random_ = random;
  return true;
}

bool Synth::play(const Sfx& sfx) {
  Command command;
  command.action = Action::Note;
  command.sound = sfx;
  switch (sfx.waveform) {
    case Waveform::Pulse: command.channel = 1; break;
    case Waveform::Triangle: command.channel = 2; break;
    case Waveform::Noise: command.channel = 3; break;
    default: return false;
  }
  return enqueue(command);
}

bool Synth::play_music(const engine::Music* track) {
  if (track) {
    if (!track->notes || track->count == 0 || track->count > 256 || track->volume > 127) return false;
    for (std::size_t i = 0; i < track->count; ++i) {
      const auto& note = track->notes[i];
      if (note.duration_ms == 0 || note.duration_ms > 5000 ||
          (note.frequency_hz != 0 && (note.frequency_hz < 20 || note.frequency_hz > 5000))) return false;
    }
  }
  Command command;
  command.action = Action::Music;
  command.music = track;
  return enqueue(command);
}

bool Synth::stop_all() {
  return enqueue(Command{});
}

bool Synth::set_muted(bool muted) {
  Command command;
  command.action = Action::Mute;
  command.muted = muted;
  return enqueue(command);
}

void Synth::consume() {
  uint32_t read = read_.load(std::memory_order_relaxed);
  const uint32_t end = write_.load(std::memory_order_acquire);
  while (read != end) {
    const Command command = queue_[read % kQueueCapacity];
    if (command.action == Action::Stop) {
      for (auto& channel : channels_) channel.duration = 0;
      start_music(nullptr);
      next_music_ = nullptr;
    } else if (command.action == Action::Mute) {
      muted_ = command.muted;
    } else if (command.action == Action::Music) {
      if (command.music != next_music_) {
        next_music_ = command.music;
        if (!music_) start_music(next_music_);
      }
    } else {
      start_channel(channels_[command.channel], command.sound);
    }
    ++read;
    read_.store(read, std::memory_order_release);
  }
}

void Synth::start_channel(Channel& channel, const Sfx& sound) {
  channel = Channel{};
  channel.sound = sound;
  Tone& tone = channel.sound.tone;
  tone.frequency_hz = std::clamp<int>(tone.frequency_hz, 20, 5000);
  tone.end_frequency_hz = std::clamp<int>(tone.end_frequency_hz, 20, 5000);
  tone.duration_ms = std::clamp<int>(tone.duration_ms, 1, 5000);
  tone.volume = std::min<int>(tone.volume, 127);
  if (tone.duty != 12 && tone.duty != 25 && tone.duty != 50) tone.duty = 50;
  channel.duration = samples_for(tone.duration_ms);
  channel.attack = std::min(samples_for(tone.attack_ms), channel.duration);
  channel.release = std::min(samples_for(tone.release_ms), channel.duration);
}

void Synth::start_music(const engine::Music* track) {
  music_ = track;
  music_note_ = 0;
  music_gain_ = 0;
  music_channel_ = Channel{};
}

int Synth::music_sample() {
  if (!music_) return 0;
  if (music_ != next_music_) {
    if (music_gain_ > 0) --music_gain_;
    if (music_gain_ == 0) {
      start_music(next_music_);
      if (!music_) return 0;
    }
  } else if (music_gain_ < kMusicFadeSamples) {
    ++music_gain_;
  }
  if (music_channel_.age >= music_channel_.duration) {
    const auto& note = music_->notes[music_note_];
    music_note_ = (music_note_ + 1) % music_->count;
    Sfx sound;
    sound.waveform = Waveform::Triangle;
    sound.tone = {note.frequency_hz, note.frequency_hz, note.duration_ms, 5, 10,
                  static_cast<uint8_t>(note.frequency_hz ? music_->volume : 0), 50};
    start_channel(music_channel_, sound);
  }
  return sample(music_channel_) * static_cast<int>(music_gain_) / static_cast<int>(kMusicFadeSamples);
}

int Synth::sample(Channel& channel) {
  if (channel.age >= channel.duration) return 0;
  const Tone& tone = channel.sound.tone;
  const int frequency = tone.frequency_hz +
      (static_cast<int32_t>(tone.end_frequency_hz) - tone.frequency_hz) *
      static_cast<int32_t>(channel.age) / static_cast<int32_t>(channel.duration);
  const uint32_t step = static_cast<uint32_t>((static_cast<uint64_t>(frequency) << 32) / kSampleRate);
  int wave = 0;
  switch (channel.sound.waveform) {
    case Waveform::Pulse: {
      // 12 indica il duty 12,5%, senza float nella callback.
      const uint32_t threshold = tone.duty == 12 ? 0x20000000u :
                                 tone.duty == 25 ? 0x40000000u : 0x80000000u;
      wave = channel.phase < threshold ? 127 : -127;
      break;
    }
    case Waveform::Triangle: {
      const int position = channel.phase >> 23;
      wave = position < 256 ? position - 128 : 383 - position;
      break;
    }
    case Waveform::Noise:
      wave = channel.noise & 1 ? 127 : -127;
      if (channel.phase + step < channel.phase) channel.noise = next_random(channel.noise);
      break;
  }
  channel.phase += step;
  int amplitude = tone.volume;
  if (channel.attack && channel.age < channel.attack) {
    amplitude = amplitude * channel.age / channel.attack;
  }
  const uint32_t remaining = channel.duration - channel.age - 1;
  if (channel.release && remaining < channel.release) {
    amplitude = amplitude * remaining / channel.release;
  }
  ++channel.age;
  return wave * amplitude / 127;
}

void Synth::fill(uint8_t* samples, size_t count) {
  consume();
  for (size_t i = 0; i < count; ++i) {
    const bool triangle_effect = channels_[2].age < channels_[2].duration;
    const int melody = music_sample();
    int mixed = triangle_effect ? 0 : melody;
    for (auto& channel : channels_) mixed += sample(channel);
    samples[i] = muted_ ? 128 : std::clamp(mixed + 128, 0, 255);
  }
}

}  // namespace engine
