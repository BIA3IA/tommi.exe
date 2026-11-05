#include "observer_effects.h"

#include "../engine/font.h"

namespace game {
namespace {

constexpr uint16_t kCase = 0x2947;
constexpr uint16_t kEdge = 0x526C;
constexpr uint16_t kScreen = 0x0863;
constexpr uint16_t kSignal = 0x6D76;
constexpr uint16_t kIris = 0xC6E8;
constexpr uint16_t kRim = 0x73E3;
constexpr uint16_t kShine = 0xFFFC;
constexpr uint16_t kPurple = 0x7253;
constexpr int kRevealTicks = 24;
constexpr int kCloseTicks = 60;

void monitor(engine::Canvas& canvas, int x, int y, int w, int h) {
  canvas.fill_rect(x, y, w, h, kCase);
  canvas.draw_rect(x, y, w, h, kEdge);
  canvas.fill_rect(x + 3, y + 3, w - 6, h - 9, kScreen);
  canvas.fill_rect(x + w - 7, y + h - 4, 3, 2, kSignal);
}

void static_monitor(engine::Canvas& canvas, int x, uint32_t tick, int seed) {
  monitor(canvas, x, 34, 28, 30);
  const int phase = static_cast<int>((tick / 8) % 8);
  // Only a handful of dim fragments move; the whole screen never flashes.
  for (int i = 0; i < 5; ++i) {
    const int sx = x + 4 + (seed * 3 + i * 7 + phase * 3) % 16;
    const int sy = 39 + (seed + i * 5 + phase) % 14;
    canvas.fill_rect(sx, sy, 5, 1, i & 1 ? kEdge : kSignal);
  }
}

}  // namespace

void ObserverEffects::reset(bool solved, bool exited) {
  ticks_ = 0;
  solved_ = solved;
  closing_ = exited;
  reveal_ticks_ = solved ? kRevealTicks : 0;
  close_ticks_ = exited ? kCloseTicks : 0;
  close_from_ = solved ? 12 : 24;
}

void ObserverEffects::update() {
  ++ticks_;
  if (closing_) {
    if (close_ticks_ < kCloseTicks) ++close_ticks_;
  } else if (solved_ && reveal_ticks_ < kRevealTicks) {
    ++reveal_ticks_;
  }
}

void ObserverEffects::reveal() {
  if (solved_) return;
  solved_ = true;
  reveal_ticks_ = 0;
}

void ObserverEffects::close_eye() {
  if (closing_) return;
  close_from_ = aperture();
  closing_ = true;
  close_ticks_ = 0;
}

bool ObserverEffects::eye_closed() const { return closing_ && close_ticks_ >= kCloseTicks; }

int ObserverEffects::aperture() const {
  if (closing_) return close_from_ * (kCloseTicks - close_ticks_) / kCloseTicks;
  const int open = solved_ ? 24 - 12 * reveal_ticks_ / kRevealTicks : 24;
  const int blink = static_cast<int>(ticks_ % 180) - 150;
  if (blink >= 0 && blink < 8) {
    const int distance = blink < 4 ? 3 - blink : blink - 4;
    return open * distance / 3;
  }
  return open;
}

void ObserverEffects::draw_eye(engine::Canvas& canvas) const {
  if (!canvas.touches(26, 48)) return;
  const int open = aperture();
  if (open <= 0) {
    canvas.fill_rect(180, 48, 120, 4, kRim);
    canvas.fill_rect(172, 44, 8, 4, kRim);
    canvas.fill_rect(300, 44, 8, 4, kRim);
    return;
  }
  constexpr int kWidth = 38;
  constexpr int kHeight = 12;
  constexpr int kLook[] = {0, 1, 0, -1};
  const int look = closing_ ? 0 : kLook[(ticks_ / 80) % 4];
  for (int j = 0; j < kHeight; ++j) {
    const int y = 26 + j * 4;
    if (!canvas.touches(y, 4)) continue;
    const int dy = 2 * j + 1 - kHeight;
    if (dy * 2 < -open || dy * 2 > open) continue;
    for (int i = 0; i < kWidth; ++i) {
      const int dx = 2 * i + 1 - kWidth;
      const int radius = dx * dx * kHeight * kHeight + dy * dy * kWidth * kWidth;
      constexpr int kBoundary = kWidth * kWidth * kHeight * kHeight;
      if (radius > kBoundary) continue;
      uint16_t color = radius > kBoundary * 3 / 4 ? kRim : kIris;
      const int pupil = i - kWidth / 2 - look;
      if (pupil >= -1 && pupil <= 1 && dy > -10 && dy < 10) color = kScreen;
      if (open > 16 && i == 24 + look && j == 3) color = kShine;
      canvas.fill_rect(164 + i * 4, y, 4, 4, color);
    }
  }
}

void ObserverEffects::draw_background(engine::Canvas& canvas) const {
  // Frames follow the existing interact rectangles; the entrance at x384 stays clear.
  if (canvas.touches(16, 112)) {
    canvas.fill_rect(16, 20, 116, 52, 0x18C4);
    canvas.draw_rect(16, 20, 116, 52, kCase);
    static_monitor(canvas, 32, ticks_, 1);
    static_monitor(canvas, 64, ticks_, 2);
    static_monitor(canvas, 96, ticks_, 3);
    static_monitor(canvas, 354, ticks_, 4);
    canvas.fill_rect(152, 18, 176, 64, kCase);
    canvas.draw_rect(152, 18, 176, 64, kEdge);
    canvas.fill_rect(158, 22, 164, 56, 0x0000);
    canvas.fill_rect(164, 76, 152, 2, kPurple);
    draw_eye(canvas);

    const char* labels[] = {"USER", "MEM", solved_ ? "---" : "???"};
    for (int i = 0; i < 3; ++i) {
      const int x = 184 + i * 36;
      monitor(canvas, x, 90, 32, 38);
      engine::Font::draw_text(canvas, x + 4, 96, labels[i], kSignal);
      canvas.fill_rect(x + 5, 108, 22, 2, i == 2 && solved_ ? kPurple : kEdge);
      canvas.fill_rect(x + 5, 113, i == 2 && !solved_ ? 10 : 18, 2, kSignal);
    }
  }

  if (canvas.touches(72, 124)) {
    canvas.fill_rect(20, 72, 3, 102, kEdge);
    canvas.fill_rect(23, 171, 9, 3, kEdge);
    canvas.fill_rect(8, 108, 4, 76, kPurple);
    canvas.fill_rect(12, 108, 11, 4, kPurple);
    canvas.fill_rect(14, 128, 3, 60, kScreen);
    canvas.fill_rect(17, 185, 15, 3, kScreen);
    monitor(canvas, 450, 158, 28, 36);
    if (solved_) {
      for (int i = 0; i < 3; ++i) canvas.fill_rect(455, 165 + i * 5, 16 - i * 3, 2, kSignal);
    } else {
      canvas.fill_rect(454, 162, 20, 24, 0x0000);
    }
  }
}

}  // namespace game
