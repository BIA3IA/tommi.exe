#pragma once

#include <cstdint>

#include "../engine/game_state.h"
#include "object_bark_catalog.h"

namespace game {

// Un mazzo separato per oggetto: le due letture originali precedono le varianti.
class ObjectBarks {
 public:
  ObjectBarks();
  const char* choose(const char* script, const engine::GameState& state);

 private:
  uint32_t used_[kObjectBarkGroupCount] = {};
  int8_t last_[kObjectBarkGroupCount];
  bool second_read_[kObjectBarkGroupCount] = {};
  uint32_t random_ = 0;
  char label_[64] = {};
};

}  // namespace game
