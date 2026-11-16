#pragma once

#include "../engine/font.h"
#include "../engine/input.h"

namespace game {

inline engine::Input touch_controls(const engine::Input& input, int top = 0) {
  int x = 0, y = 0;
  if (input.clicked(x, y) && x >= 424 && y >= top && y < top + 80) {
    return input.without_touch().with_press(y < top + 40 ? platform::BTN_MENU : platform::BTN_B);
  }
  return input;
}

inline void draw_touch_controls(engine::Canvas& canvas, int top = 0) {
  canvas.fill_rect(424, top, 56, 36, TFT_BLACK);
  canvas.draw_rect(424, top, 56, 36, 0x8410);
  engine::Font::draw_text(canvas, 428, top + 10, "MENU", TFT_WHITE, 2);
  canvas.fill_rect(424, top + 40, 56, 36, TFT_BLACK);
  canvas.draw_rect(424, top + 40, 56, 36, 0x8410);
  engine::Font::draw_text(canvas, 446, top + 50, "B", TFT_WHITE, 2);
}

}  // namespace game
