#pragma once

#include <cstdint>

#include "../platform/platform.h"

namespace engine {

// poll() va chiamato a ogni giro del loop (circa ogni ms), update() una volta per tick di logica.
// - Antirimbalzo: un cambiamento conta solo se resta stabile per kDebounceMs.
// - Le pressioni avvenute tra due tick restano memorizzate, così un tocco breve non si perde.
class Input {
 public:
  static constexpr uint32_t kDebounceMs = 5;

  void poll(uint32_t now_ms) {
    const uint8_t raw = platform::buttons();
    if (raw != candidate_) {
      candidate_ = raw;
      candidate_since_ms_ = now_ms;
    } else if (raw != stable_ && now_ms - candidate_since_ms_ >= kDebounceMs) {
      pending_presses_ |= raw & ~stable_;
      stable_ = raw;
    }
  }

  void update() {
    held_ = stable_;
    presses_ = pending_presses_;
    pending_presses_ = 0;
  }

  bool held(platform::Button b) const { return held_ & b; }
  bool pressed(platform::Button b) const { return presses_ & b; }

 private:
  uint8_t candidate_ = 0;
  uint32_t candidate_since_ms_ = 0;
  uint8_t stable_ = 0;
  uint8_t pending_presses_ = 0;
  uint8_t held_ = 0;
  uint8_t presses_ = 0;
};

}  // namespace engine
