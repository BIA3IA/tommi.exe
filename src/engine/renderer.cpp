#include "renderer.h"

namespace engine {

bool Renderer::begin(lgfx::LGFX_Device& display) {
  display_ = &display;
  canvas_.setColorDepth(16);
  return canvas_.createSprite(kWidth, kHeight) != nullptr;
}

void Renderer::present() {
  constexpr int out_width = kWidth * kScale;
  const auto* src = static_cast<const lgfx::swap565_t*>(canvas_.getBuffer());

  display_->startWrite();
  for (int y = 0; y < kHeight; ++y) {
    auto* out = line_buffers_[y & 1];
    const auto* row = src + y * kWidth;
    for (int x = 0; x < kWidth; ++x) {
      out[x * 2] = row[x];
      out[x * 2 + 1] = row[x];
    }
    for (int i = 0; i < out_width; ++i) out[out_width + i] = out[i];
    display_->pushImageDMA(0, y * kScale, out_width, kScale, out);
  }
  display_->waitDMA();
  display_->endWrite();
}

}  // namespace engine
