#pragma once

#include <cstdint>

#include "../engine/canvas.h"

namespace game {

class StationEffects {
 public:
  void reset(bool solved);
  void solve();
  void update();
  void start_train();
  bool train_ready() const;
  void draw_background(engine::Canvas& canvas) const;
  void draw_foreground(engine::Canvas& canvas) const;

 private:
  uint32_t ticks_ = 0;
  uint16_t clearing_ticks_ = 0;
  uint16_t train_ticks_ = 0;
  bool solved_ = false;
  bool train_started_ = false;
};

}  // namespace game
