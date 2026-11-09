#include "object_barks.h"

#include <cstdio>
#include <cstring>

#include "../engine/random.h"
#include "../platform/platform.h"

namespace game {

ObjectBarks::ObjectBarks() {
  for (auto& last : last_) last = -1;
}

const char* ObjectBarks::choose(const char* script, const engine::GameState& state) {
  for (std::size_t g = 0; g < kObjectBarkGroupCount; ++g) {
    const auto& group = kObjectBarkGroups[g];
    if (std::strcmp(script, group.script) != 0) continue;
    if (!state.flag_named(group.seen_flag)) {
      used_[g] = 0;
      last_[g] = -1;
      second_read_[g] = false;
      return nullptr;
    }
    if (!second_read_[g]) {
      second_read_[g] = true;
      return nullptr;
    }
    int available[32];  // used_ è una maschera a 32 bit
    int count = 0;
    for (int pass = 0; pass < 2 && count == 0; ++pass) {
      if (pass) used_[g] = 0;
      for (int i = 0; i < group.count; ++i) {
        if (!(used_[g] & (1u << i)) && (i != last_[g] || group.count == 1)) available[count++] = i;
      }
    }
    if (!count) return nullptr;
    if (!random_) random_ = platform::millis() | 1;
    const int pick = available[(engine::lcg_next(random_) >> 8) % static_cast<uint32_t>(count)];
    used_[g] |= 1u << pick;
    last_[g] = static_cast<int8_t>(pick);
    std::snprintf(label_, sizeof(label_), "%s_%d", group.prefix, pick + 1);
    return label_;
  }
  return nullptr;
}

}  // namespace game
