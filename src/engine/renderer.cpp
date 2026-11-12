#include "renderer.h"

namespace engine {

bool Renderer::begin(lgfx::LGFX_Device& display) {
  display_ = &display;
  for (auto& band : bands_) {
    band.setColorDepth(16);
    if (!band.createSprite(Canvas::kWidth, kBandHeight)) return false;
  }
  return true;
}

void Renderer::render(Drawable& content) {
  display_->startWrite();
  for (int top = 0, i = 0; top < Canvas::kHeight; top += kBandHeight, ++i) {
    // Questo buffer è partito due fasce fa: la fascia di mezzo ha atteso che finisse.
    LGFX_Sprite& band = bands_[i & 1];
    Canvas canvas(band, top);
    content.draw(canvas);
    display_->pushImageDMA(0, top, Canvas::kWidth, kBandHeight,
                           static_cast<const lgfx::swap565_t*>(band.getBuffer()));
    content.between_bands();
  }
  display_->waitDMA();
  display_->endWrite();
}

}  // namespace engine
