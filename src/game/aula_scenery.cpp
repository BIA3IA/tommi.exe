#include "aula_scenery.h"

#include "../engine/font.h"
#include "../engine/image.h"

namespace game {
namespace {

constexpr uint16_t kFloor = 0x4187;
constexpr uint16_t kSeam = 0x3946;
constexpr uint16_t kWall = 0x49C8;
constexpr uint16_t kShade = 0x28E4;
constexpr uint16_t kWood = 0x7289;
constexpr uint16_t kPaper = 0xDDF3;
constexpr uint16_t kScreenOff = 0x1083;
constexpr uint16_t kScreenOn = 0x64F5;

void mark(engine::Canvas& canvas, int x, int y, int shape, uint16_t color) {
  constexpr int widths[4][9] = {
      {1, 1, 3, 3, 5, 5, 7, 7, 9},
      {5, 7, 9, 9, 9, 9, 9, 7, 5},
      {1, 3, 5, 7, 9, 7, 5, 3, 1},
      {9, 9, 9, 9, 9, 9, 9, 9, 9},
  };
  for (int row = 0; row < 9; ++row) {
    const int width = widths[shape][row];
    canvas.fill_rect(x + (9 - width) / 2, y + row, width, 1, color);
  }
}

void dot(engine::Canvas& canvas, int x, int y, bool filled, uint16_t ink, uint16_t paper) {
  mark(canvas, x, y, 1, ink);
  if (filled) return;
  constexpr int hole[] = {3, 5, 5, 5, 3};
  for (int row = 0; row < 5; ++row) {
    canvas.fill_rect(x + 2 + (5 - hole[row]) / 2, y + 2 + row, hole[row], 1, paper);
  }
}

void workstation(engine::Canvas& canvas, int x, int y, bool active, bool on, int row, int side) {
  engine::draw_image(canvas, gen::img::images_aula_desk, x, y + 14, {0, 14, 40, 18});
  canvas.fill_rect(x + 39, y + 17, 1, 8, kShade);
  canvas.fill_rect(x + 33, y + 25, 3, 7, kWood);
  canvas.fill_rect(x + 9, y + 21, 22, 3, kShade);
  canvas.fill_rect(x + 11, y + 22, 18, 1, kPaper);
  canvas.fill_rect(x + 4, y, 32, 18, kShade);
  canvas.fill_rect(x + 6, y + 2, 28, 5, on ? kScreenOn : kScreenOff);
  if (on) {
    canvas.fill_rect(x + 8, y + 3, 10, 1, kPaper);
    canvas.fill_rect(x + 8, y + 5, 21, 1, kPaper);
  }
  if (active) {
    canvas.fill_rect(x + 4, y + 8, 32, 10, kScreenOff);
    mark(canvas, x + 7, y + 9, row, kPaper);
    canvas.fill_rect(x + 19, y + 9, 1, 9, kWood);
    const bool hollow = row < 2 ? side == 0 : side == 1;
    dot(canvas, x + 23, y + 9, !hollow, kPaper, kScreenOff);
  } else {
    // Il cavo termina fuori dalla presa: questi posti non fanno parte del percorso.
    canvas.fill_rect(x + 34, y + 19, 1, 7, kSeam);
    canvas.fill_rect(x + 34, y + 25, 4, 1, kSeam);
    canvas.fill_rect(x + 37, y + 24, 2, 3, kShade);
  }
}

void desk(engine::Canvas& canvas, int row, int side, bool on) {
  const int x = side ? 288 : 64;
  const int y = 96 + row * 48;
  if (!canvas.touches(y, 32)) return;
  for (int place = 0; place < 3; ++place) {
    const bool active = place == (side ? 0 : 2);
    workstation(canvas, x + place * 44, y, active, active && on, row, side);
  }
  char number[] = {static_cast<char>('1' + row), side ? 'R' : 'L', '\0'};
  engine::Font::draw_text(canvas, side ? x - 16 : x + 132, y + 17, number, kPaper);
}

}  // namespace

void draw_aula_background(engine::Canvas& canvas, const AulaState& state) {
  canvas.fill(kFloor);
  for (int y = 64; y < 288; y += 16) {
    if (!canvas.touches(y, 16)) continue;
    canvas.fill_rect(32, y, 416, 1, kSeam);
    for (int x = 32 + ((y / 16) % 2) * 32; x < 448; x += 64) {
      canvas.fill_rect(x, y, 1, 16, kSeam);
    }
  }
  canvas.fill_rect(0, 0, 480, 56, kWall);
  canvas.fill_rect(0, 0, 480, 3, kShade);
  canvas.fill_rect(32, 54, 416, 3, kWood);
  canvas.fill_rect(0, 56, 32, 264, kShade);
  canvas.fill_rect(448, 56, 32, 264, kShade);
  canvas.fill_rect(29, 56, 3, 232, kWood);
  canvas.fill_rect(448, 56, 3, 232, kWood);
  canvas.fill_rect(32, 288, 192, 32, kWall);
  canvas.fill_rect(256, 288, 192, 32, kWall);
  canvas.fill_rect(32, 288, 192, 3, kWood);
  canvas.fill_rect(256, 288, 192, 3, kWood);

  engine::draw_image(canvas, gen::img::images_aula_board, 64, 8);
  engine::draw_image(canvas, gen::img::images_aula_projector, 192, 0);
  if (canvas.touches(9, 8)) engine::Font::draw_text(canvas, 211, 9, "LEZIONE 7", kShade);
  if (canvas.touches(22, 15)) {
    canvas.fill_rect(208, 22, 64, 15, kPaper);
    dot(canvas, 210, 25, false, kShade, kPaper);
    canvas.fill_rect(229, 29, 13, 1, kShade);
    canvas.fill_triangle(240, 26, 240, 32, 245, 29, kShade);
    dot(canvas, 252, 25, true, kShade, kPaper);
  }
  engine::draw_image(canvas, gen::img::images_aula_clock, 352, 12);
  engine::draw_image(canvas, gen::img::images_aula_lectern, 128, 56);
  engine::draw_image(canvas, gen::img::images_aula_window, 0, 80);
  engine::draw_image(canvas, gen::img::images_aula_poster, 448, 192);
  if (canvas.touches(195, 8)) engine::Font::draw_text(canvas, 451, 195, "IT", kPaper);
  if (canvas.touches(231, 8)) engine::Font::draw_text(canvas, 451, 231, "POLI", kPaper);
  for (int row = 0; row < 4; ++row) {
    for (int side = 0; side < 2; ++side) desk(canvas, row, side, state.pc_on[row * 2 + side]);
  }

  // Il corridoio e il varco restano pavimento, anche sotto il telaio della porta.
  engine::draw_image(canvas, gen::img::images_aula_exit, 224, 288);
  if (canvas.touches(297, 18)) {
    engine::Font::draw_text(canvas, 296, 297, "L'AULA CHIUDE", kPaper);
    engine::Font::draw_text(canvas, 305, 307, "ALLE 20:00", kPaper);
  }
}

}  // namespace game
