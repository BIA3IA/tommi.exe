#include "game_loop.h"

#include <cstdio>

#include "../platform/platform.h"
#include "font.h"

namespace engine {

static_assert(Canvas::kWidth == platform::kScreenWidth && Canvas::kHeight == platform::kScreenHeight,
              "il canvas copre esattamente lo schermo");

bool GameLoop::begin() {
  if (!renderer_.begin(platform::display())) return false;
  next_tick_ms_ = platform::millis();
  fps_window_start_ms_ = next_tick_ms_;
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

  const uint32_t before = platform::millis();
  renderer_.render(*this);
  frame_ms_ = platform::millis() - before;

  ++frames_in_window_;
  if (now - fps_window_start_ms_ >= 1000) {
    fps_ = frames_in_window_;
    frames_in_window_ = 0;
    fps_window_start_ms_ = now;
  }
}

void GameLoop::between_bands() { input_.poll_buttons(platform::millis()); }

void GameLoop::draw(Canvas& canvas) {
  scenes_.draw(canvas);
  if (show_stats_ && canvas.top() == 0) {
    char info[32];
    std::snprintf(info, sizeof(info), "%d fps %lu ms", fps_, static_cast<unsigned long>(frame_ms_));
    canvas.fill_rect(0, 0, Font::text_width(info) + 4, 12, TFT_BLACK);
    Font::draw_text(canvas, 2, 2, info, TFT_WHITE);
  }
}

}  // namespace engine
