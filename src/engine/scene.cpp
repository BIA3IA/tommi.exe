#include "scene.h"

namespace engine {

namespace {
const Input kNoInput;
}

void SceneManager::start(Scene* scene) {
  current_ = scene;
  next_ = nullptr;
  phase_ = Phase::None;
  if (current_) current_->enter();
}

void SceneManager::change(Scene* next, int fade_ticks) {
  if (phase_ != Phase::None) return;
  next_ = next;
  fade_ticks_ = fade_ticks > 0 ? fade_ticks : 1;
  tick_ = 0;
  phase_ = Phase::Out;
}

void SceneManager::update(const Input& input) {
  switch (phase_) {
    case Phase::None:
      if (current_) current_->update(input);
      break;
    case Phase::Out:
      if (current_) current_->update(kNoInput);
      if (++tick_ >= fade_ticks_) {
        if (current_) current_->exit();
        current_ = next_;
        next_ = nullptr;
        if (current_) current_->enter();
        tick_ = 0;
        phase_ = Phase::In;
      }
      break;
    case Phase::In:
      if (current_) current_->update(kNoInput);
      if (++tick_ >= fade_ticks_) phase_ = Phase::None;
      break;
  }
}

void SceneManager::draw(Canvas& canvas) {
  if (current_) {
    current_->draw(canvas);
  } else {
    canvas.fill(TFT_BLACK);
  }
  if (phase_ == Phase::Out) darken(canvas, 256 * (fade_ticks_ - tick_) / fade_ticks_);
  if (phase_ == Phase::In) darken(canvas, 256 * tick_ / fade_ticks_);
}

void darken(Canvas& canvas, int level) {
  if (level >= 256) return;
  for (int y = canvas.top(); y < canvas.bottom(); ++y) {
    uint16_t* px = canvas.row(y);
    for (int x = 0; x < Canvas::kWidth; ++x) {
      if (level <= 0) {
        px[x] = 0;
        continue;
      }
      // Il canvas tiene i pixel RGB565 con i byte scambiati.
      const uint16_t v = static_cast<uint16_t>((px[x] >> 8) | (px[x] << 8));
      const int r = ((v >> 11) & 0x1F) * level >> 8;
      const int g = ((v >> 5) & 0x3F) * level >> 8;
      const int b = (v & 0x1F) * level >> 8;
      const uint16_t out = static_cast<uint16_t>((r << 11) | (g << 5) | b);
      px[x] = static_cast<uint16_t>((out >> 8) | (out << 8));
    }
  }
}

}  // namespace engine
