#include "observer_effects.h"

#include "../engine/font.h"
#include "../engine/image.h"

namespace game {
namespace {

constexpr uint16_t kCase = 0x2947;
constexpr uint16_t kEdge = 0x526C;
constexpr uint16_t kScreen = 0x0863;
constexpr uint16_t kSignal = 0x6D76;
constexpr uint16_t kSclera = 0xB6F1;
constexpr uint16_t kRim = 0x73E3;
constexpr uint16_t kShine = 0xFFFC;
constexpr uint16_t kPurple = 0x7253;
constexpr int kRevealTicks = 24;
constexpr int kCloseTicks = 60;

void monitor(engine::Canvas& canvas, int x, int y) {
  engine::draw_image(canvas, gen::img::images_observer_monitor, x, y);
  canvas.fill_rect(x + 5, y + 5, 22, 21, kScreen);
  for (int row = 0; row < 5; ++row) canvas.fill_rect(x + 5, y + 6 + row * 4, 22, 1, 0x10A4);
}

void static_monitor(engine::Canvas& canvas, int x, uint32_t tick, int seed) {
  monitor(canvas, x, 30);
  const int phase = static_cast<int>((tick / 8) % 8);
  // Pochi frammenti deboli: il rumore non deve far lampeggiare lo schermo.
  for (int i = 0; i < 5; ++i) {
    const int sx = x + 6 + (seed * 3 + i * 7 + phase * 3) % 14;
    const int sy = 37 + (seed + i * 5 + phase) % 16;
    canvas.fill_rect(sx, sy, 5, 1, i & 1 ? kEdge : kSignal);
  }
}

void cable(engine::Canvas& canvas, int x, int y, int length, uint16_t color) {
  canvas.fill_rect(x - 1, y, 4, length, 0x0842);
  canvas.fill_rect(x, y, 1, length, color);
  for (int yy = y + 8; yy < y + length; yy += 20) canvas.fill_rect(x - 2, yy, 6, 2, kCase);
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
  if (!canvas.touches(16, 56)) return;
  const int open = aperture();
  constexpr int kHalfWidth = 52;
  constexpr int kLook[] = {0, 1, 0, -1};
  const int look = closing_ ? 0 : kLook[(ticks_ / 80) % 4] * 2;
  if (open <= 0) {
    for (int x = -kHalfWidth; x <= kHalfWidth; x += 2) {
      const int y = 46 + (kHalfWidth * kHalfWidth - x * x) * 4 / (kHalfWidth * kHalfWidth);
      canvas.fill_rect(240 + x, y, 2, 2, kRim);
    }
    return;
  }
  // La mandorla arriva a punta; l'iride resta circolare anche quando la palpebra scende.
  for (int x = -kHalfWidth; x <= kHalfWidth; x += 2) {
    const int half = open * (kHalfWidth * kHalfWidth - x * x) / (kHalfWidth * kHalfWidth);
    canvas.fill_rect(240 + x, 44 - half - 2, 2, 2, 0x3A89);
    canvas.fill_rect(240 + x, 44 + half, 2, 2, kRim);
    for (int y = -half; y < half; y += 2) {
      if (!canvas.touches(44 + y, 2)) continue;
      const int ix = x - look;
      const int radius = ix * ix + y * y;
      uint16_t color = y < -half + 4 ? 0x84AD : kSclera;
      if (radius <= 19 * 19) {
        color = radius > 16 * 16 ? 0x3A89 : kRim;
        if (radius < 15 * 15 && ((ix + y + 48) % 8 < 2)) color = 0xAD66;
        if (ix >= -2 && ix <= 2) color = kScreen;
        if (ix >= 4 && ix <= 8 && y >= -10 && y <= -6) color = kShine;
      }
      if ((44 + y) % 4 == 0 && color == kSclera) color = 0x9DED;
      canvas.fill_rect(240 + x, 44 + y, 2, 2, color);
    }
  }
}

void ObserverEffects::draw_background(engine::Canvas& canvas) const {
  constexpr uint16_t kFloor = 0x10A3;
  constexpr uint16_t kSeam = 0x0862;
  constexpr uint16_t kWall = 0x18C5;
  canvas.fill_rect(0, 0, 480, 320, kFloor);
  canvas.fill_triangle(176, 128, 304, 128, 328, 200, 0x10C3);
  canvas.fill_triangle(176, 128, 328, 200, 152, 200, 0x10C3);
  for (int y = 64; y < 288; y += 32) {
    if (!canvas.touches(y, 32)) continue;
    canvas.fill_rect(32, y, 416, 1, kSeam);
    for (int x = 32; x < 448; x += 32) {
      canvas.fill_rect(x, y, 1, 32, kSeam);
      canvas.fill_rect(x + 5, y + 5, 2, 1, 0x18C4);
      canvas.fill_rect(x + 26, y + 26, 2, 1, 0x18C4);
    }
  }
  canvas.fill_rect(0, 0, 480, 64, kWall);
  canvas.fill_rect(0, 0, 480, 4, 0x0842);
  canvas.fill_rect(32, 61, 352, 3, kCase);
  canvas.fill_rect(416, 61, 32, 3, kCase);
  canvas.fill_rect(0, 64, 32, 64, 0x1083);
  canvas.fill_rect(0, 192, 32, 128, 0x1083);
  canvas.fill_rect(448, 64, 32, 256, 0x1083);
  canvas.fill_rect(0, 288, 480, 32, 0x1083);
  canvas.fill_rect(32, 288, 416, 3, kCase);
  canvas.fill_rect(28, 64, 3, 64, kCase);
  canvas.fill_rect(28, 192, 3, 96, kCase);
  canvas.fill_rect(449, 64, 3, 224, kCase);
  canvas.fill_rect(32, 5, 352, 2, kEdge);
  canvas.fill_rect(416, 5, 32, 2, kEdge);

  // Il varco a nord e i rettangoli d'interazione conservano le coordinate della mappa.
  canvas.fill_rect(384, 0, 32, 64, kFloor);
  canvas.fill_rect(382, 0, 2, 30, kEdge);
  canvas.fill_rect(416, 0, 2, 30, kEdge);
  canvas.fill_rect(387, 3, 26, 2, kSignal);
  canvas.fill_rect(390, 20, 20, 1, kSeam);
  canvas.fill_rect(390, 40, 20, 1, kSeam);

  if (canvas.touches(6, 78)) {
    canvas.fill_rect(156, 6, 168, 78, 0x0842);
    canvas.draw_rect(156, 6, 168, 78, kEdge);
    canvas.draw_rect(159, 9, 162, 72, kCase);
    canvas.fill_rect(164, 12, 152, 62, 0x0000);
    for (int y = 16; y < 74; y += 4) canvas.fill_rect(166, y, 148, 1, 0x0841);
    draw_eye(canvas);
    canvas.fill_rect(164, 77, 104, 1, kPurple);
    canvas.fill_rect(304, 77, 4, 2, closing_ ? kPurple : kSignal);
    for (int x = 272; x < 298; x += 4) canvas.fill_rect(x, 77, 2, 3, 0x0842);
    static_monitor(canvas, 32, ticks_, 1);
    static_monitor(canvas, 64, ticks_, 2);
    static_monitor(canvas, 96, ticks_, 3);
    static_monitor(canvas, 352, ticks_, 4);
  }

  canvas.fill_rect(162, 84, 2, 52, 0x0842);
  canvas.fill_rect(164, 134, 12, 2, kCase);
  engine::draw_image(canvas, gen::img::images_observer_desk, 176, 116);
  if (canvas.touches(90, 38)) {
    const char* labels[] = {"USER", "MEM", solved_ ? "---" : "???"};
    for (int i = 0; i < 3; ++i) {
      const int x = 184 + i * 36;
      monitor(canvas, x, 90);
      engine::Font::draw_text(canvas, x + 5, 96, labels[i], kSignal);
      canvas.fill_rect(x + 6, 108, 20, 2, i == 2 && solved_ ? kPurple : kEdge);
      canvas.fill_rect(x + 6, 113, i == 2 && !solved_ ? 10 : 18, 2, kSignal);
    }
  }
  engine::draw_image(canvas, gen::img::images_observer_chair, 216, 148);

  if (canvas.touches(64, 128)) {
    cable(canvas, 8, 64, 116, kPurple);
    cable(canvas, 15, 72, 116, 0x31A7);
    cable(canvas, 23, 64, 108, kEdge);
    canvas.fill_rect(8, 178, 18, 2, kPurple);
    canvas.fill_rect(15, 186, 14, 2, 0x31A7);
    canvas.fill_rect(23, 170, 9, 2, kEdge);
    canvas.fill_rect(4, 146, 24, 12, 0x9C90);
    canvas.fill_rect(7, 149, 15, 1, kCase);
    canvas.fill_rect(7, 153, 11, 1, kCase);
    cable(canvas, 454, 112, 42, 0x31A7);
  }
  if (canvas.touches(152, 48)) {
    canvas.fill_rect(448, 152, 32, 48, kCase);
    engine::draw_image(canvas, gen::img::images_observer_monitor, 448, 156);
    canvas.fill_rect(453, 161, 22, 21, 0x0000);
    if (solved_) {
      for (int i = 0; i < 3; ++i) canvas.fill_rect(455, 165 + i * 5, 16 - i * 3, 2, kSignal);
    }
    canvas.fill_rect(452, 195, 23, 2, kEdge);
    for (int x = 454; x < 474; x += 4) canvas.fill_rect(x, 195, 1, 2, 0x0842);
  }
  engine::draw_image(canvas, gen::img::images_observer_rack, 0, 32);
  engine::draw_image(canvas, gen::img::images_observer_rack, 448, 32);
  engine::draw_image(canvas, gen::img::images_observer_rack, 0, 208);
  engine::draw_image(canvas, gen::img::images_observer_rack, 448, 208);
  canvas.fill_rect(32, 280, 96, 2, 0x0842);
  canvas.fill_rect(32, 283, 96, 1, kPurple);
  engine::draw_image(canvas, gen::img::images_observer_apples, 64, 256);
}

}  // namespace game
