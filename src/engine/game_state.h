#pragma once

#include <cstddef>
#include <cstdint>

#include "../generated/story.h"

namespace engine {

struct GameState {
  static constexpr std::size_t kFlagCapacity = gen::story::kFlagCount ? gen::story::kFlagCount : 1;
  static constexpr std::size_t kCounterCapacity = gen::story::kCounterCount ? gen::story::kCounterCount : 1;

  bool flags[kFlagCapacity] = {};
  uint8_t counters[kCounterCapacity] = {};
  char cat_name[11] = {};
};

}  // namespace engine
