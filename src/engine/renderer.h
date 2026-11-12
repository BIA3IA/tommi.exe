#pragma once

#include <LovyanGFX.hpp>

#include "canvas.h"

namespace engine {

class Drawable {
 public:
  virtual ~Drawable() = default;
  virtual void draw(Canvas& canvas) = 0;
  // Mentre la fascia appena disegnata parte in DMA. Niente SPI qui: il bus è occupato dal display.
  virtual void between_bands() {}
};

// Disegna lo schermo a fasce: mentre una fascia parte in DMA si disegna la successiva.
class Renderer {
 public:
  static constexpr int kBandHeight = 32;

  bool begin(lgfx::LGFX_Device& display);
  void render(Drawable& content);

 private:
  lgfx::LGFX_Device* display_ = nullptr;
  LGFX_Sprite bands_[2];
};

}  // namespace engine
