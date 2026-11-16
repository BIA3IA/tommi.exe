#include "game_loop.h"

#include "../platform/platform.h"

namespace engine {

static_assert(Canvas::kWidth == platform::kScreenWidth && Canvas::kHeight == platform::kScreenHeight,
              "il canvas copre esattamente lo schermo");

bool GameLoop::begin() {
  if (!renderer_.begin(platform::display())) return false;
  next_tick_ms_ = platform::millis();
  return true;
}

void GameLoop::step() {
  const uint32_t now = platform::millis();
  input_.poll(now);

  // Confronti con segno: reggono anche il giro di millis().
  if (static_cast<int32_t>(now - next_tick_ms_) < 0) {
    lgfx::delay(1);
    return;
  }

  int ticks = 0;
  while (static_cast<int32_t>(now - next_tick_ms_) >= 0 && ticks < kMaxCatchUp) {
    input_.update();
    scenes_.update(input_);
    next_tick_ms_ += kTickMs;
    ++ticks;
  }
  if (static_cast<int32_t>(now - next_tick_ms_) >= 0) next_tick_ms_ = now + kTickMs;

  renderer_.render(*this);
}

void GameLoop::between_bands() { input_.poll_buttons(platform::millis()); }

void GameLoop::draw(Canvas& canvas) { scenes_.draw(canvas); }

}  // namespace engine
