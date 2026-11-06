#include "object_barks.h"

#include <cstdio>
#include <cstring>

#include "../platform/platform.h"

namespace game {
namespace {

bool inspected(const engine::GameState& state, const char* name) {
  for (std::size_t i = 0; i < gen::story::kFlagCount; ++i) {
    if (std::strcmp(gen::story::kFlagNames[i].name, name) == 0) return state.flags[gen::story::kFlagNames[i].id];
  }
  return false;
}

}  // namespace

ObjectBarks::ObjectBarks() {
  for (auto& last : last_) last = -1;
}

const char* ObjectBarks::choose(const char* script, const engine::GameState& state) {
  for (std::size_t g = 0; g < kObjectBarkGroupCount; ++g) {
    const auto& group = kObjectBarkGroups[g];
    if (std::strcmp(script, group.script) != 0) continue;
    if (!inspected(state, group.seen_flag)) {
      used_[g] = 0;
      last_[g] = -1;
      second_read_[g] = false;
      return nullptr;
    }
    if (!second_read_[g]) {
      second_read_[g] = true;
      return nullptr;
    }
    int available[32];
    int count = 0;
    for (int pass = 0; pass < 2 && count == 0; ++pass) {
      if (pass) used_[g] = 0;
      for (int i = 0; i < group.count; ++i) {
        if (!(used_[g] & (1u << i)) && (i != last_[g] || group.count == 1)) available[count++] = i;
      }
    }
    if (!count) return nullptr;
    if (!random_) random_ = platform::millis() | 1;
    random_ = random_ * 1664525u + 1013904223u;
    const int pick = available[(random_ >> 8) % count];
    used_[g] |= 1u << pick;
    last_[g] = static_cast<int8_t>(pick);
    std::snprintf(label_, sizeof(label_), "%s_%d", group.prefix, pick + 1);
    return label_;
  }
  return nullptr;
}

}  // namespace game
