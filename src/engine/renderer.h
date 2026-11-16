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
// Una fascia uguale a quella del fotogramma prima non si rispedisce: la SPI è il collo di bottiglia.
class Renderer {
 public:
  static constexpr int kBandHeight = 32;
  static constexpr int kBandCount = Canvas::kHeight / kBandHeight;
  static_assert(kBandCount * kBandHeight == Canvas::kHeight, "le fasce coprono lo schermo senza resto");

  bool begin(lgfx::LGFX_Device& display);
  void render(Drawable& content);

 private:
  lgfx::LGFX_Device* display_ = nullptr;
  LGFX_Sprite bands_[2];
  uint32_t sent_[kBandCount] = {};
  bool sent_valid_ = false;
};

}  // namespace engine
