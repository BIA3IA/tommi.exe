#include "station_effects.h"

#include <algorithm>

#include "../engine/font.h"
#include "../engine/image.h"

namespace game {
namespace {

constexpr uint16_t kFloor = 0x2107;
constexpr uint16_t kSeam = 0x2127;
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
  engine::draw_image(canvas, gen::img::images_station_board, x, 32);
  const int width = engine::Font::text_width(destination);
  engine::Font::draw_text(canvas, x + (96 - width) / 2, 45, destination, kCream);
}

void clock(engine::Canvas& canvas, int x, int hour, int phase, bool running, bool diamond) {
  if (!canvas.touches(64, 32)) return;
  engine::draw_image(canvas, gen::img::images_station_clock, x, 64);
  const int cx = x + 16, cy = 80;
  // Sotto il 12, dove nessuna lancetta arriva: così resta sempre visibile.
  if (diamond) {
    canvas.fill_rect(cx, cy - 10, 2, 1, 0x7DFF);
    canvas.fill_rect(cx - 1, cy - 9, 4, 1, 0x2B7F);
    canvas.fill_rect(cx, cy - 8, 2, 1, 0x1A5B);
  }
  // Le ore sono sempre "e undici": la lancetta corta è un poco oltre l'ora, la lunga sugli 11 minuti.
  constexpr int hour_x[] = {0, 3, 5, 5, 4, 2, 0, -3, -5, -5, -4, -2};
  constexpr int hour_y[] = {-5, -4, -2, 0, 3, 5, 5, 4, 2, 0, -3, -5};
  line(canvas, cx, cy, cx + hour_x[hour], cy + hour_y[hour], kWall);
  line(canvas, cx + 1, cy, cx + 1 + hour_x[hour], cy + hour_y[hour], kWall);
  line(canvas, cx, cy, cx + 8, cy - 4, kWall);
  if (running) {
    constexpr int hand_x[] = {0, 6, 9, 6, 0, -6, -9, -6};
    constexpr int hand_y[] = {-9, -6, 0, 6, 9, 6, 0, -6};
    line(canvas, cx, cy, cx + hand_x[phase % 8], cy + hand_y[phase % 8], 0xB28A);
  }
  canvas.fill_rect(cx, cy, 2, 2, running ? kAmber : kWall);
}

void lamp(engine::Canvas& canvas, int x, int y) {
  engine::draw_image(canvas, gen::img::images_station_lamp, x, y);
  if (!canvas.touches(y + 24, 24)) return;
  // Gradini di luce opachi: nessun blending o buffer aggiuntivo sul display.
  for (int row = 4; row < 28; ++row) {
    const int half = 4 + row / 2;
    const uint16_t color = row < 10 ? 0x3948 : row < 20 ? 0x3147 : 0x2947;
    canvas.fill_rect(x + 8 - half, y + 20 + row, half * 2, 1, color);
  }
}

void train(engine::Canvas& canvas, int ticks) {
  const int progress = std::min(ticks, kTrainArrivalTicks);
  const int x = 480 - 416 * progress / kTrainArrivalTicks;
  canvas.fill_rect(x + 4, 2, 344, 26, kCream);
  canvas.fill_rect(x, 6, 352, 18, kCream);
  canvas.fill_rect(x + 4, 3, 344, 3, kMetal);
  canvas.fill_rect(x + 8, 3, 336, 1, 0xEF5B);
  canvas.fill_rect(x + 8, 7, 336, 1, 0xA514);
  canvas.fill_rect(x + 3, 22, 346, 3, kAmber);
  for (int i = 0; i < 8; ++i) {
    const int wx = x + 15 + i * 41;
    canvas.fill_rect(wx, 9, 25, 10, kWall);
    canvas.fill_rect(wx + 2, 10, 21, 7, kGlass);
    canvas.fill_rect(wx + 4, 11, 2, 5, 0x2A70);
    canvas.fill_rect(wx + 2, 18, 21, 1, 0xDD2D);
    canvas.fill_rect(wx + 29, 7, 1, 14, 0xAD54);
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
  for (int wheel : {26, 94, 254, 322}) {
    canvas.fill_rect(x + wheel, 26, 10, 3, kWall);
    canvas.fill_rect(x + wheel + 3, 26, 4, 2, kMetal);
  }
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

void StationEffects::set_clocks(uint8_t left, uint8_t middle, uint8_t right) {
  clock_steps_[0] = left;
  clock_steps_[1] = middle;
  clock_steps_[2] = right;
}

int StationEffects::clock_hour(int clock, int steps) {
  // Partono sulle nove, sulle cinque (le 17:11) e sulle quattro: deve combaciare con station.story.
  constexpr int kStart[] = {9, 5, 4};
  return (kStart[clock] + steps) % 12;
}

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
  for (int y = 112; y < 312; y += 32) {
    if (!canvas.touches(y, 32)) continue;
    canvas.fill_rect(32, y, 416, 1, kSeam);
    for (int x = 32 + ((y / 32) % 2) * 32; x < 448; x += 64) {
      canvas.fill_rect(x, y, 1, 32, kSeam);
      canvas.fill_rect(x + 8, y + 17, 17, 1, 0x2948);
    }
  }
  for (int y = 136; y < 300; y += 28) {
    if (!canvas.touches(y, 6)) continue;
    for (int x : {96, 304}) {
      canvas.fill_rect(x + y % 17, y, 28, 1, 0x31AB);
      canvas.fill_rect(x + 8 + y % 17, y + 3, 16, 1, 0x2949);
    }
  }

  canvas.fill_rect(0, 0, 480, 32, 0x0842);
  for (int x = 8; x < 480; x += 28) {
    canvas.fill_rect(x, 5, 10, 21, 0x3947);
    canvas.fill_rect(x + 1, 8, 8, 1, kFrame);
    canvas.fill_rect(x + 1, 22, 8, 1, kFrame);
  }
  canvas.fill_rect(0, 4, 480, 2, kMetal);
  canvas.fill_rect(0, 7, 480, 1, 0x2949);
  canvas.fill_rect(0, 25, 480, 2, kMetal);
  canvas.fill_rect(0, 28, 480, 2, 0x6A8C);
  canvas.fill_rect(0, 30, 480, 2, kAmber);
  if (train_started_) train(canvas, train_ticks_);

  canvas.fill_rect(0, 32, 480, 64, kWall);
  canvas.fill_rect(0, 32, 480, 2, 0x6248);
  for (int x : {32, 176, 304, 448}) {
    canvas.fill_rect(x, 34, 3, 60, 0x3147);
    canvas.fill_rect(x + 3, 34, 1, 60, 0x6248);
  }
  canvas.fill_rect(0, 94, 480, 3, 0x6A8C);
  lamp(canvas, 48, 66);
  lamp(canvas, 166, 66);
  lamp(canvas, 294, 66);
  lamp(canvas, 400, 66);
  sign(canvas, 64, "MILANO");
  sign(canvas, 192, "ZÜRICH");
  sign(canvas, 320, "MILANO");
  clock(canvas, 96, clock_hour(0, clock_steps_[0]), 0, false, false);
  clock(canvas, 224, clock_hour(1, clock_steps_[1]), static_cast<int>((ticks_ / 15) % 8), solved_, true);
  clock(canvas, 352, clock_hour(2, clock_steps_[2]), 0, false, false);

  canvas.fill_rect(0, 96, 32, 64, kWall);
  canvas.fill_rect(0, 224, 32, 96, kWall);
  canvas.fill_rect(448, 96, 32, 224, kWall);
  canvas.fill_rect(28, 96, 4, 64, 0x6248);
  canvas.fill_rect(28, 224, 4, 88, 0x6248);
  canvas.fill_rect(448, 96, 4, 216, 0x6248);
  canvas.fill_rect(32, 312, 416, 8, kWall);
  canvas.fill_rect(32, 310, 416, 2, 0x6248);
  engine::draw_image(canvas, gen::img::images_station_stairs, 0, 160);
  engine::draw_image(canvas, gen::img::images_station_poster, 3, 108);
  engine::draw_image(canvas, gen::img::images_station_timetable, 453, 112);
  engine::draw_image(canvas, gen::img::images_station_poster, 453, 236);

  engine::draw_image(canvas, gen::img::images_station_bench, 32, 96);
  engine::draw_image(canvas, gen::img::images_station_lost_property, 32, 224);
  engine::draw_image(canvas, gen::img::images_station_puddle, 64, 256);
  engine::draw_image(canvas, gen::img::images_station_table, 224, 224);
  if (kuromi_waiting_) {
    canvas.fill_rect(235, 228, 11, 10, 0xF5D9);
    canvas.fill_rect(235, 228, 11, 1, 0xFE7B);
    canvas.fill_rect(238, 230, 1, 2, 0x18C3);
    canvas.fill_rect(242, 230, 1, 2, 0x18C3);
    canvas.fill_rect(239, 232, 3, 3, 0x18C3);
    canvas.fill_rect(240, 233, 1, 1, 0xF5D9);
  }
  if (!solved_) {
    canvas.fill_rect(234, 233, 13, 9, 0xE4B5);
    canvas.fill_rect(235, 234, 4, 1, 0xF5DB);
    canvas.fill_rect(240, 234, 1, 7, 0xBD12);
  }
  engine::draw_image(canvas, gen::img::images_station_terminal, 416, 96);
  canvas.fill_rect(429, 105, 6, 2, solved_ ? 0x6E57 : kRain);
  engine::draw_image(canvas, gen::img::images_station_ticket, 416, 128);
  engine::draw_image(canvas, gen::img::images_station_vending, 416, 160);

  // Separare la cimasa evita una traversa sul corpo di Bia, senza spostare il solido.
  canvas.fill_rect(354, 209, 92, 29, 0x08C5);
  canvas.fill_rect(354, 209, 3, 29, 0x6248);
  canvas.fill_rect(357, 209, 1, 29, 0x9BD1);
  canvas.fill_rect(442, 209, 3, 29, 0x6248);
  canvas.fill_rect(441, 209, 1, 29, 0x9BD1);
  engine::draw_image(canvas, gen::img::images_station_shop, 352, 198, {0, 0, 96, 12});
  engine::draw_image(canvas, gen::img::images_station_shop, 352, 236, {0, 12, 96, 52});
}

void StationEffects::draw_foreground(engine::Canvas& canvas) const {
  const int drops = 28 * (kClearTicks - clearing_ticks_) / kClearTicks;
  for (int i = 0; i < drops; ++i) {
    const int x = static_cast<int>((i * 83 + ticks_ * 3) % 480);
    const int y = 98 + static_cast<int>((i * 47 + ticks_ * 7) % 210);
    if (!canvas.touches(y, 6)) continue;
    for (int d = 0; d < 6; ++d) {
      canvas.fill_rect(x - d / 2, y + d, 1, 1, kRain);
    }
  }
}

}  // namespace game
