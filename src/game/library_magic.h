#pragma once

#include <cstdint>

#include "../engine/canvas.h"

namespace game {

class LibraryMagic {
 public:
  static constexpr int kBookX = 240;
  static constexpr int kBookY = 224;
  static constexpr int kDuration = 120;

  void reset() { remaining_ = 0; }
  void start() { remaining_ = kDuration; }
  void update();
  bool active() const { return remaining_ > 0; }
  void draw_background(engine::Canvas& canvas) const;
  void draw_foreground(engine::Canvas& canvas) const;

 private:
  uint8_t remaining_ = 0;
};

}  // namespace game
