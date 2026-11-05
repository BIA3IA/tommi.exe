#pragma once

#include <cstdint>

#include "../engine/canvas.h"

namespace game {

class ObserverEffects {
 public:
  void reset(bool solved, bool exited);
  void update();
  void reveal();
  void close_eye();
  bool eye_closed() const;
  void draw_background(engine::Canvas& canvas) const;

 private:
  void draw_eye(engine::Canvas& canvas) const;
  int aperture() const;

  uint32_t ticks_ = 0;
  bool solved_ = false;
  bool closing_ = false;
  int reveal_ticks_ = 0;
  int close_ticks_ = 0;
  int close_from_ = 24;
};

}  // namespace game
