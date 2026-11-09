#include "actor.h"

#include <cstring>
#include <iterator>

#include "game_loop.h"
#include "image.h"

namespace engine {

bool parse_facing(const char* name, Facing& out) {
  static const char* const kNames[] = {"down", "right", "up", "left"};
  for (std::size_t i = 0; i < std::size(kNames); ++i) {
    if (name && std::strcmp(name, kNames[i]) == 0) {
      out = static_cast<Facing>(i);
      return true;
    }
  }
  return false;
}

void Actor::set_walking(bool walking) {
  // Ripartire dal primo passo, altrimenti il piede "salta" a metà animazione.
  if (walking != walking_) ticks_ = 0;
  walking_ = walking;
}

const gen::img::Animation* Actor::animation(const char* name) const {
  const gen::img::Animation* any_row = nullptr;
  for (int i = 0; i < sheet_->animation_count; ++i) {
    const auto& a = sheet_->animations[i];
    if (std::strcmp(a.name, name) != 0) continue;
    if (a.row == static_cast<int>(facing_)) return &a;
    if (a.row < 0) any_row = &a;
  }
  return any_row;
}

void Actor::draw(Canvas& canvas) const {
  if (!visible || !sheet_) return;
  const int row = static_cast<int>(facing_);
  int column = 0;
  const gen::img::Animation* a = walking_ ? animation("walk") : nullptr;
  if (!a) a = animation("idle");
  if (a && a->count > 0 && !still) {
    const uint32_t ms = ticks_ * GameLoop::kTickMs;
    column = a->first + static_cast<int>((ms / sheet_->frame_ms) % a->count);
  }
  draw_frame(canvas, *sheet_, column, row, x_, y_);
}

}  // namespace engine
