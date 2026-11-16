#include "renderer.h"

namespace engine {

namespace {

uint32_t fingerprint(const LGFX_Sprite& band) {
  const auto* words = static_cast<const uint32_t*>(band.getBuffer());
  constexpr int kWords = Canvas::kWidth * Renderer::kBandHeight / 2;
  uint32_t hash = 2166136261u;
  for (int i = 0; i < kWords; ++i) hash = (hash ^ words[i]) * 16777619u;
  return hash;
}

}  // namespace

bool Renderer::begin(lgfx::LGFX_Device& display) {
  display_ = &display;
  for (auto& band : bands_) {
    band.setColorDepth(16);
    if (!band.createSprite(Canvas::kWidth, kBandHeight)) return false;
  }
  sent_valid_ = false;
  return true;
}

void Renderer::render(Drawable& content) {
  display_->startWrite();
  for (int i = 0; i < kBandCount; ++i) {
    const int top = i * kBandHeight;
    LGFX_Sprite& band = bands_[i & 1];
    Canvas canvas(band, top);
    content.draw(canvas);
    const uint32_t hash = fingerprint(band);
    if (sent_valid_ && hash == sent_[i]) {
      // Di solito è la spedizione della fascia successiva ad aspettare che questo buffer si liberi.
      // Saltandola, il prossimo disegno finirebbe sopra un buffer ancora in viaggio.
      display_->waitDMA();
    } else {
      display_->pushImageDMA(0, top, Canvas::kWidth, kBandHeight,
                             static_cast<const lgfx::swap565_t*>(band.getBuffer()));
      sent_[i] = hash;
    }
    content.between_bands();
  }
  sent_valid_ = true;
  display_->waitDMA();
  display_->endWrite();
}

}  // namespace engine
