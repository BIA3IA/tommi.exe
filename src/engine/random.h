#pragma once

#include <cstdint>

namespace engine {

// Congruenziale lineare (Numerical Recipes): basta per le scelte del gioco e dà la stessa sequenza
// su PC e scheda, quindi i test la possono riprodurre.
inline uint32_t lcg_next(uint32_t& state) {
  state = state * 1664525u + 1013904223u;
  return state;
}

}  // namespace engine
