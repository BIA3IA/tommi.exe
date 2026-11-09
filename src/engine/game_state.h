#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "../generated/story.h"

namespace engine {

struct GameState {
  static constexpr std::size_t kFlagCapacity = gen::story::kFlagCount ? gen::story::kFlagCount : 1;
  static constexpr std::size_t kCounterCapacity = gen::story::kCounterCount ? gen::story::kCounterCount : 1;

  bool flags[kFlagCapacity] = {};
  uint8_t counters[kCounterCapacity] = {};
  char cat_name[11] = {};

  bool flag(gen::story::Flag f) const { return flags[static_cast<std::size_t>(f)]; }
  bool& flag(gen::story::Flag f) { return flags[static_cast<std::size_t>(f)]; }
  uint8_t counter(gen::story::Counter c) const { return counters[static_cast<std::size_t>(c)]; }

  // Per i nomi che arrivano da mappe e tabelle di testo; un flag che non esiste è spento.
  bool flag_named(const char* name) const {
    for (std::size_t i = 0; i < gen::story::kFlagCount; ++i) {
      if (std::strcmp(gen::story::kFlagNames[i].name, name) == 0) return flags[gen::story::kFlagNames[i].id];
    }
    return false;
  }
};

}  // namespace engine
