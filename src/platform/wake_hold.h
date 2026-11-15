#pragma once

#include <cstdint>

namespace platform {

// Dal deep sleep ci si sveglia tenendo premuto MENU. Lo switch di MENU rimbalza a lungo appena
// premuto, quindi conta come lasciato solo se resta su per kReleaseMs di fila.
class WakeHold {
 public:
  static constexpr uint32_t kHoldMs = 3000;
  static constexpr uint32_t kReleaseMs = 150;
  enum class State { Holding, Awake, Released };

  explicit WakeHold(uint32_t now) : start_(now), up_since_(now) {}

  State update(bool pressed, uint32_t now) {
    if (pressed) {
      up_ = false;
    } else {
      if (!up_) up_since_ = now;
      up_ = true;
      if (now - up_since_ >= kReleaseMs) return State::Released;
    }
    return pressed && now - start_ >= kHoldMs ? State::Awake : State::Holding;
  }

 private:
  uint32_t start_;
  uint32_t up_since_;
  bool up_ = false;
};

}  // namespace platform
