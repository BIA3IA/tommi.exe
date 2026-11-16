#pragma once

#include <cstdint>

namespace engine {

// La logica del gioco gira a passi fissi: animazioni, attese e testo contano in tick.
inline constexpr uint32_t kTicksPerSecond = 30;
inline constexpr uint32_t kTickMs = 1000 / kTicksPerSecond;

}  // namespace engine
