#include "library_magic.h"

namespace game {
namespace {

constexpr uint16_t kInk = 0x18C3;
constexpr uint16_t kCover = 0x6150;
constexpr uint16_t kCoverLight = 0x8215;
constexpr uint16_t kGold = 0xDDAE;
constexpr uint16_t kPaper = 0xE6D5;
constexpr uint16_t kMana = 0x6E5B;
constexpr uint16_t kManaDim = 0x3371;

void gleam(engine::Canvas& canvas, int x, int y, uint16_t color) {
  canvas.fill_rect(x - 1, y, 3, 1, color);
  canvas.fill_rect(x, y - 1, 1, 3, color);
}

void paper_cat(engine::Canvas& canvas, int x, int y) {
  if (!canvas.touches(y - 9, 19)) return;
  canvas.fill_triangle(x - 6, y - 2, x - 6, y - 9, x - 1, y - 4, kGold);
  canvas.fill_triangle(x + 6, y - 2, x + 6, y - 9, x + 1, y - 4, kGold);
  canvas.fill_rect(x - 6, y - 4, 13, 9, kGold);
  canvas.fill_rect(x - 5, y - 3, 11, 7, kPaper);
  canvas.fill_rect(x - 3, y - 1, 1, 2, kInk);
  canvas.fill_rect(x + 3, y - 1, 1, 2, kInk);
  canvas.fill_rect(x, y + 2, 1, 1, kCover);
  canvas.fill_triangle(x, y + 4, x - 5, y + 9, x + 5, y + 9, kGold);
  canvas.fill_triangle(x, y + 4, x - 3, y + 8, x + 3, y + 8, kPaper);
  canvas.fill_rect(x + 6, y + 5, 3, 1, kPaper);
  canvas.fill_rect(x + 8, y + 2, 1, 4, kPaper);
}

}  // namespace

void LibraryMagic::update() {
  if (remaining_ > 0) --remaining_;
}

void LibraryMagic::draw_background(engine::Canvas& canvas) const {
  constexpr int x = kBookX, y = kBookY;
  if (!canvas.touches(y, 22)) return;
  canvas.fill_rect(x + 2, y + 19, 27, 3, kInk);
  canvas.fill_rect(x, y + 2, 28, 18, kInk);
  canvas.fill_rect(x + 2, y + 3, 25, 15, kPaper);
  canvas.fill_rect(x + 3, y + 16, 23, 1, kGold);
  canvas.fill_rect(x, y, 27, 17, kCover);
  canvas.fill_rect(x + 1, y, 2, 17, kCoverLight);
  canvas.draw_rect(x + 4, y + 2, 20, 13, kGold);
  // Due steli dorati si incurvano intorno alla gemma, sulla copertina del libro degli incantesimi.
  for (int row = 0; row < 9; ++row) {
    const int bend = row < 5 ? row / 2 : (8 - row) / 2;
    canvas.fill_rect(x + 8 + bend, y + 4 + row, 1, 1, kGold);
    canvas.fill_rect(x + 20 - bend, y + 4 + row, 1, 1, kGold);
  }
  canvas.fill_triangle(x + 11, y + 3, x + 14, y + 6, x + 17, y + 3, kGold);
  canvas.fill_triangle(x + 11, y + 13, x + 14, y + 10, x + 17, y + 13, kGold);
  canvas.fill_rect(x + 13, y + 7, 3, 3, active() ? kMana : kPaper);
  canvas.fill_rect(x + 14, y + 6, 1, 5, active() ? kMana : kPaper);
}

void LibraryMagic::draw_foreground(engine::Canvas& canvas) const {
  if (!active()) return;
  const int age = kDuration - remaining_;
  const int phase = (age / 3) % 16;
  const int sway = phase < 8 ? phase - 4 : 12 - phase;
  const int rise = age < 72 ? age * 2 / 3 : 48;
  const int x = kBookX + 14 + sway;
  const int y = kBookY - 10 - rise;
  if (remaining_ > 12 || (remaining_ / 3) % 2 == 0) paper_cat(canvas, x, y);
  for (int i = 0; i < 4; ++i) {
    const int lift = (age + i * 13) % 44;
    const int px = kBookX + 3 + i * 7 + ((age / 8 + i) % 3 - 1);
    const int py = kBookY - 2 - lift;
    gleam(canvas, px, py, i % 2 ? kManaDim : kMana);
  }
}

}  // namespace game
