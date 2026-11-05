#pragma once

#include <cstdint>

#include <LovyanGFX.hpp>

namespace engine {

// Lo schermo intero non sta in RAM (480×320×2 byte), quindi si disegna una fascia alla volta.
// Le coordinate sono sempre quelle dello schermo: ciò che cade fuori dalla fascia viene scartato.
class Canvas {
 public:
  static constexpr int kWidth = 480;
  static constexpr int kHeight = 320;

  Canvas(LGFX_Sprite& band, int top) : band_(band), top_(top) {}

  int top() const { return top_; }
  int bottom() const { return top_ + band_.height(); }
  bool touches(int y, int h) const { return y < bottom() && y + h > top_; }

  // Pixel RGB565 con i byte scambiati, come li vuole il display.
  uint16_t* row(int y) const {
    return static_cast<uint16_t*>(band_.getBuffer()) + (y - top_) * kWidth;
  }

  void fill(uint16_t color) { band_.fillScreen(color); }
  void fill_rect(int x, int y, int w, int h, uint16_t color) { band_.fillRect(x, y - top_, w, h, color); }
  void draw_rect(int x, int y, int w, int h, uint16_t color) { band_.drawRect(x, y - top_, w, h, color); }
  void fill_triangle(int x0, int y0, int x1, int y1, int x2, int y2, uint16_t color) {
    band_.fillTriangle(x0, y0 - top_, x1, y1 - top_, x2, y2 - top_, color);
  }

 private:
  LGFX_Sprite& band_;
  int top_;
};

}  // namespace engine
