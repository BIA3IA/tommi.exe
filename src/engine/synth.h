#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>

namespace engine {

enum class Waveform : uint8_t { Pulse, Triangle, Noise };

struct Tone {
  uint16_t frequency_hz = 440;
  uint16_t end_frequency_hz = 440;
  uint16_t duration_ms = 40;
  uint16_t attack_ms = 2;
  uint16_t release_ms = 15;
  uint8_t volume = 40;
  uint8_t duty = 50;
};

struct Voice {
  Tone tone;
  uint16_t variation_hz = 20;
  uint8_t every = 1;
};

struct Sfx {
  Waveform waveform = Waveform::Pulse;
  Tone tone;
};

class Synth {
 public:
  static constexpr uint32_t kSampleRate = 11025;
  static constexpr uint32_t kQueueCapacity = 32;

  explicit Synth(uint32_t seed = 1) : random_(seed ? seed : 1) {}
  ~Synth();
  Synth(const Synth&) = delete;
  Synth& operator=(const Synth&) = delete;

  bool begin();
  // Un solo produttore; false significa coda piena, riprovare al tick successivo.
  bool blip(const Voice& voice);
  bool play(const Sfx& sfx);
  bool stop_all();
  bool set_muted(bool muted);
  // Un solo consumatore: la callback della piattaforma, oppure i test.
  void fill(uint8_t* samples, size_t count);

 private:
  enum class Action : uint8_t { Note, Stop, Mute };
  struct Command {
    Action action = Action::Stop;
    uint8_t channel = 0;
    Sfx sound;
    bool muted = false;
  };
  struct Channel {
    Sfx sound;
    uint32_t phase = 0;
    uint32_t age = 0;
    uint32_t duration = 0;
    uint32_t attack = 0;
    uint32_t release = 0;
    uint32_t noise = 1;
  };

  bool enqueue(const Command& command);
  void consume();
  int sample(Channel& channel);
  static void audio_fill(void* context, uint8_t* samples, size_t count);

  Command queue_[kQueueCapacity];
  std::atomic<uint32_t> write_{0};
  std::atomic<uint32_t> read_{0};
  Channel channels_[4];
  uint32_t random_;
  bool muted_ = false;
  bool begun_ = false;
};

}  // namespace engine
