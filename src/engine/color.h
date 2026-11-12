#pragma once

#include <cstdint>

namespace engine {

// Colore RGB565 a step/steps della strada fra from e to, canale per canale.
inline uint16_t mix565(uint16_t from, uint16_t to, int step, int steps) {
  const auto channel = [&](int shift, int mask) {
    const int a = (from >> shift) & mask, b = (to >> shift) & mask;
    return ((a + (b - a) * step / steps) & mask) << shift;
  };
  return static_cast<uint16_t>(channel(11, 31) | channel(5, 63) | channel(0, 31));
}

}  // namespace engine
