#include "station_effects.h"

#include <algorithm>

#include "../engine/font.h"

namespace game {
namespace {

constexpr uint16_t kFloor = 0x2107;
constexpr uint16_t kSeam = 0x318A;
constexpr uint16_t kWall = 0x1084;
constexpr uint16_t kFrame = 0x52AD;
constexpr uint16_t kMetal = 0x8410;
constexpr uint16_t kCream = 0xCE57;
constexpr uint16_t kAmber = 0xED67;
constexpr uint16_t kGlass = 0x19CD;
constexpr uint16_t kRain = 0x6BD4;
constexpr int kClearTicks = 90;
constexpr int kTrainArrivalTicks = 72;
constexpr int kTrainDoorTicks = 18;

void line(engine::Canvas& canvas, int x0, int y0, int x1, int y1, uint16_t color) {
  const int dx = x1 > x0 ? x1 - x0 : x0 - x1;
  const int dy = y1 > y0 ? y1 - y0 : y0 - y1;
  const int sx = x0 < x1 ? 1 : -1;
  const int sy = y0 < y1 ? 1 : -1;
  int error = dx - dy;
  for (;;) {
    canvas.fill_rect(x0, y0, 1, 1, color);
    if (x0 == x1 && y0 == y1) break;
    const int twice = 2 * error;
    if (twice > -dy) { error -= dy; x0 += sx; }
    if (twice < dx) { error += dx; y0 += sy; }
  }
}

void sign(engine::Canvas& canvas, int x, const char* destination) {
  canvas.fill_rect(x, 32, 96, 32, kFrame);
  canvas.fill_rect(x + 2, 34, 92, 25, kWall);
  canvas.fill_rect(x + 3, 59, 90, 2, kAmber);
  const int width = engine::Font::text_width(destination);
  engine::Font::draw_text(canvas, x + (96 - width) / 2, 43, destination, kCream);
}

void clock(engine::Canvas& canvas, int x, int minute, bool running) {
  canvas.fill_rect(x + 4, 64, 24, 30, kFrame);
  canvas.fill_rect(x + 1, 68, 30, 22, kFrame);
  canvas.fill_rect(x + 5, 67, 22, 24, kCream);
  canvas.fill_rect(x + 3, 70, 26, 18, kCream);
  const int cx = x + 16, cy = 79;
  for (int i = -1; i <= 1; i += 2) {
    canvas.fill_rect(cx - 1, cy + i * 10, 2, 2, kWall);
    canvas.fill_rect(cx + i * 10, cy - 1, 2, 2, kWall);
  }
  constexpr int hand_x[] = {0, 5, 8, 5, 0, -5, -8, -5};
  constexpr int hand_y[] = {-9, -6, 0, 6, 9, 6, 0, -6};
  line(canvas, cx, cy, cx - 5, cy + 4, kWall);
  line(canvas, cx, cy, cx + hand_x[minute % 8], cy + hand_y[minute % 8], kWall);
  canvas.fill_rect(cx - 1, cy - 1, 3, 3, running ? kAmber : kWall);
}

void machine(engine::Canvas& canvas, int y, uint16_t screen, int buttons) {
  canvas.fill_rect(416, y, 32, 32, kFrame);
  canvas.fill_rect(419, y + 2, 26, 27, kWall);
  canvas.fill_rect(422, y + 5, 20, 11, screen);
  canvas.fill_rect(424, y + 8, 12, 1, kCream);
  for (int i = 0; i < buttons; ++i) canvas.fill_rect(422 + i * 6, y + 21, 3, 3, kAmber);
  canvas.fill_rect(426, y + 31, 4, 1, kMetal);
  canvas.fill_rect(439, y + 31, 4, 1, kMetal);
}

void train(engine::Canvas& canvas, int ticks) {
  const int progress = std::min(ticks, kTrainArrivalTicks);
  const int x = 480 - 416 * progress / kTrainArrivalTicks;
  canvas.fill_rect(x + 4, 2, 344, 26, kCream);
  canvas.fill_rect(x, 6, 352, 18, kCream);
  canvas.fill_rect(x + 4, 3, 344, 3, kMetal);
  canvas.fill_rect(x + 3, 22, 346, 3, kAmber);
  for (int i = 0; i < 8; ++i) {
    const int wx = x + 15 + i * 41;
    canvas.fill_rect(wx, 9, 25, 10, kWall);
    canvas.fill_rect(wx + 2, 10, 21, 7, kGlass);
    canvas.fill_rect(wx + 4, 11, 2, 5, 0x2A70);
  }
  const int opening = std::clamp(ticks - kTrainArrivalTicks, 0, kTrainDoorTicks) * 8 / kTrainDoorTicks;
  const int door = x + 164;
  canvas.fill_rect(door, 6, 24, 20, kWall);
  canvas.fill_rect(door + 1, 7, 11 - opening, 18, kMetal);
  canvas.fill_rect(door + 12 + opening, 7, 11 - opening, 18, kMetal);
  if (opening < 4) {
    canvas.fill_rect(door + 4, 10, 4 - opening, 6, kGlass);
    canvas.fill_rect(door + 16 + opening, 10, 4 - opening, 6, kGlass);
  }
  canvas.fill_rect(x + 5, 17, 3, 4, kAmber);
  canvas.fill_rect(x + 344, 17, 3, 4, 0xA945);
}

}  // namespace

void StationEffects::reset(bool solved) {
  ticks_ = 0;
  solved_ = solved;
  clearing_ticks_ = solved ? kClearTicks : 0;
  train_ticks_ = 0;
  train_started_ = false;
}

void StationEffects::solve() { solved_ = true; }

void StationEffects::update() {
  ++ticks_;
  if (solved_ && clearing_ticks_ < kClearTicks) ++clearing_ticks_;
  if (train_started_ && train_ticks_ < kTrainArrivalTicks + kTrainDoorTicks) ++train_ticks_;
}

void StationEffects::start_train() {
  if (train_started_) return;
  train_started_ = true;
  train_ticks_ = 0;
}

bool StationEffects::train_ready() const {
  return train_started_ && train_ticks_ >= kTrainArrivalTicks + kTrainDoorTicks;
}

void StationEffects::draw_background(engine::Canvas& canvas) const {
  canvas.fill_rect(0, 0, 480, 320, kFloor);
  for (int y = 112; y < 320; y += 32) {
    if (!canvas.touches(y, 32)) continue;
    canvas.fill_rect(32, y, 416, 1, kSeam);
    for (int x = 32 + ((y / 32) % 2) * 32; x < 448; x += 64) {
      canvas.fill_rect(x, y, 1, 32, kSeam);
    }
  }
  canvas.fill_rect(0, 0, 480, 32, 0x0842);
  for (int x = 8; x < 480; x += 28) canvas.fill_rect(x, 24, 14, 5, kFrame);
  canvas.fill_rect(0, 4, 480, 2, kMetal);
  canvas.fill_rect(0, 26, 480, 2, kMetal);
  canvas.fill_rect(0, 30, 480, 2, kAmber);
  if (train_started_) train(canvas, train_ticks_);

  canvas.fill_rect(0, 32, 480, 64, kWall);
  canvas.fill_rect(0, 94, 480, 3, kMetal);
  sign(canvas, 64, "MILANO");
  sign(canvas, 192, "ZÜRICH");
  sign(canvas, 320, "MILANO");
  clock(canvas, 96, 2, false);
  clock(canvas, 224, solved_ ? 1 + static_cast<int>((ticks_ / 15) % 8) : 1, solved_);
  clock(canvas, 352, 0, false);

  canvas.fill_rect(0, 96, 32, 64, kWall);
  canvas.fill_rect(0, 224, 32, 96, kWall);
  canvas.fill_rect(448, 96, 32, 224, kWall);
  canvas.fill_rect(0, 160, 16, 64, 0x0842);
  canvas.fill_rect(16, 160, 4, 64, kMetal);
  canvas.fill_rect(16, 160, 4, 3, kAmber);
  canvas.fill_rect(16, 221, 4, 3, kAmber);
  canvas.fill_rect(32, 312, 416, 8, kWall);

  // Furniture follows the existing interact rectangles exactly.
  canvas.fill_rect(34, 99, 25, 51, 0x72C7);
  for (int y = 103; y < 145; y += 7) canvas.fill_rect(35, y, 22, 2, 0xA40B);
  canvas.fill_rect(58, 102, 5, 54, kFrame);
  canvas.fill_rect(35, 101, 3, 53, kFrame);
  canvas.fill_rect(34, 228, 28, 23, 0x5ACA);
  canvas.fill_rect(37, 231, 22, 17, kWall);
  canvas.fill_rect(44, 233, 9, 3, kAmber);
  canvas.fill_rect(44, 240, 9, 2, kFrame);
  canvas.fill_rect(68, 268, 23, 8, kGlass);
  canvas.fill_rect(73, 264, 12, 3, kGlass);
  canvas.fill_rect(73, 269, 12, 1, 0x2A70);

  canvas.fill_rect(225, 229, 30, 18, 0x72C7);
  canvas.fill_rect(225, 229, 30, 3, 0xA40B);
  canvas.fill_rect(228, 247, 3, 8, kFrame);
  canvas.fill_rect(249, 247, 3, 8, kFrame);
  if (!solved_) {
    canvas.fill_rect(234, 233, 13, 9, 0xE4B5);
    canvas.fill_rect(240, 234, 1, 7, 0xBD12);
  }
  machine(canvas, 96, solved_ ? 0x33A8 : 0x39CE, 3);
  machine(canvas, 128, kGlass, 2);
  machine(canvas, 160, 0x2849, 4);

  canvas.fill_rect(352, 198, 96, 90, kFrame);
  canvas.fill_rect(355, 201, 90, 83, 0x294B);
  canvas.fill_rect(358, 204, 84, 76, kGlass);
  canvas.fill_rect(398, 201, 3, 82, kFrame);
  canvas.fill_rect(355, 281, 90, 6, 0x72C7);
  for (int x = 362; x < 438; x += 20) {
    canvas.fill_rect(x, 268, 16, 10, kMetal);
    canvas.fill_rect(x + 2, 269, 12, 5, kWall);
  }
}

void StationEffects::draw_foreground(engine::Canvas& canvas) const {
  const int drops = 28 * (kClearTicks - clearing_ticks_) / kClearTicks;
  for (int i = 0; i < drops; ++i) {
    const int x = static_cast<int>((i * 83 + ticks_ * 3) % 480);
    const int y = 98 + static_cast<int>((i * 47 + ticks_ * 7) % 210);
    for (int d = 0; d < 6; ++d) {
      canvas.fill_rect(x - d / 2, y + d, 1, 1, kRain);
    }
  }
}

}  // namespace game
