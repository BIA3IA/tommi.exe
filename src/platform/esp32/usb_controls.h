#pragma once

#include <cstdint>

namespace platform {

// Pacchetti di due byte: 0xA5, maschera dei sette tasti. Il PC rinnova lo stato ogni 50 ms.
class UsbControls {
 public:
  static constexpr uint8_t kStart = 0xA5;
  static constexpr uint32_t kTimeoutMs = 250;

  void receive(uint8_t byte, uint32_t now) {
    if (byte == kStart) {
      awaiting_mask_ = true;
      awaiting_since_ = now;
      return;
    }
    if (!awaiting_mask_) return;
    awaiting_mask_ = false;
    if ((byte & 0x80) || now - awaiting_since_ >= kTimeoutMs) return;
    const uint8_t pressed = byte & ~desired_;
    for (int i = 0; i < 7; ++i) {
      if (!(pressed & (1u << i))) continue;
      pressed_at_[i] = now;
      samples_[i] = 0;
    }
    pending_ |= pressed;
    desired_ = byte;
    received_at_ = now;
    connected_ = true;
  }

  uint8_t sample(uint32_t now) {
    if (!connected_ || now - received_at_ >= kTimeoutMs) {
      desired_ = pending_ = 0;
      connected_ = false;
      return 0;
    }
    uint8_t result = desired_;
    for (int i = 0; i < 7; ++i) {
      const uint8_t bit = 1u << i;
      if (!(pending_ & bit)) continue;
      // Anche un tap arrivato durante un fotogramma lento deve superare il debounce:
      // almeno due campioni e 20 ms, senza prolungare un tasto dopo la disconnessione.
      if ((desired_ & bit) || samples_[i] < 2 || now - pressed_at_[i] <= 20) {
        result |= bit;
        if (samples_[i] < 2) ++samples_[i];
      } else {
        pending_ &= ~bit;
      }
    }
    return result;
  }

 private:
  uint32_t pressed_at_[7] = {};
  uint32_t received_at_ = 0;
  uint32_t awaiting_since_ = 0;
  uint8_t samples_[7] = {};
  uint8_t desired_ = 0;
  uint8_t pending_ = 0;
  bool awaiting_mask_ = false;
  bool connected_ = false;
};

}  // namespace platform
