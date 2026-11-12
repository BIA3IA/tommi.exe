#include "aula_scenery.h"

#include <utility>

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
// Il blu del cartellone in stazione.
constexpr uint16_t kPoliBlue = 0x12D6;
constexpr uint16_t kPoliLight = 0x54BC;
constexpr uint16_t kPoliDark = 0x09CF;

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

// Lo sprite del poster è 32 px: troppo stretto per una frase leggibile, quindi lo disegniamo qui.
void poster(engine::Canvas& canvas, int x, int y) {
  constexpr int kW = 76;
  constexpr int kH = 48;
  if (!canvas.touches(y, kH)) return;
  canvas.fill_rect(x, y, kW, kH, kPoliDark);
  canvas.fill_rect(x + 1, y + 1, kW - 2, kH - 2, kPoliBlue);
  canvas.fill_rect(x + 1, y + 1, kW - 2, 1, kPoliLight);
  // Il logo è blu come il poster: senza la carta sotto resterebbe solo il contorno.
  canvas.fill_rect(x + 3, y + 3, 18, 18, kPaper);
  engine::draw_image(canvas, gen::img::images_polinetwork_logo_16, x + 4, y + 4);
  engine::Font::draw_centered(canvas, x + 22, kW - 22, y + 3, "ENTRA NEL", kPaper);
  engine::Font::draw_centered(canvas, x + 22, kW - 22, y + 13, "TEAM IT DI", kPaper);
  canvas.fill_rect(x + 3, y + 23, kW - 6, 10, kPaper);
  engine::Font::draw_centered(canvas, x, kW, y + 24, "POLINETWORK", kPoliBlue);
  const int text = engine::Font::draw_text(canvas, x + 4, y + 36, "LINK IN BIO!", kPaper);
  const int qx = x + 4 + text + 3;
  canvas.fill_rect(qx, y + 35, 9, 9, kPaper);
  for (const auto& [dx, dy] : {std::pair{0, 0}, {6, 0}, {0, 6}}) canvas.fill_rect(qx + dx, y + 35 + dy, 3, 3, kPoliDark);
  canvas.fill_rect(qx + 4, y + 39, 1, 1, kPoliDark);
  canvas.fill_rect(qx + 6, y + 41, 2, 1, kPoliDark);
  canvas.fill_rect(qx + 4, y + 42, 1, 2, kPoliDark);
}

// La parete sud si vede di fronte, con la base in fondo allo schermo: chi le arriva vicino
// ci passa dietro, e lei gli copre i piedi.
void south_wall(engine::Canvas& canvas) {
  if (!canvas.touches(288, 32)) return;
  canvas.fill_rect(32, 288, 192, 32, kWall);
  canvas.fill_rect(256, 288, 192, 32, kWall);
  canvas.fill_rect(32, 288, 192, 3, kWood);
  canvas.fill_rect(256, 288, 192, 3, kWood);
  engine::draw_image(canvas, gen::img::images_aula_exit, 224, 288);
  engine::Font::draw_text(canvas, 296, 297, "L'AULA CHIUDE", kPaper);
  engine::Font::draw_text(canvas, 305, 307, "ALLE 20:00", kPaper);
}

}  // namespace

void draw_aula_background(engine::Canvas& canvas, const AulaState& state) {
  // Fuori dalle pareti c'è solo buio: niente deve uscire da x=29..450.
  canvas.fill_rect(0, 0, engine::Canvas::kWidth, engine::Canvas::kHeight, kShade);
  canvas.fill_rect(32, 3, 416, 51, kWall);
  canvas.fill_rect(32, 56, 416, 264, kFloor);
  for (int y = 64; y < 288; y += 16) {
    if (!canvas.touches(y, 16)) continue;
    canvas.fill_rect(32, y, 416, 1, kSeam);
    for (int x = 32 + ((y / 16) % 2) * 32; x < 448; x += 64) {
      canvas.fill_rect(x, y, 1, 16, kSeam);
    }
  }
  canvas.fill_rect(32, 54, 416, 3, kWood);
  canvas.fill_rect(29, 3, 3, 285, kWood);
  canvas.fill_rect(448, 3, 3, 285, kWood);

  engine::draw_image(canvas, gen::img::images_aula_board, 76, 8);
  engine::draw_image(canvas, gen::img::images_aula_projector, 192, 0);
  if (canvas.touches(9, 8)) engine::Font::draw_text(canvas, 211, 9, "LEZIONE 7", kShade);
  if (canvas.touches(22, 15) && !state.slide_glitched) {
    canvas.fill_rect(208, 22, 64, 15, kPaper);
    dot(canvas, 210, 25, false, kShade, kPaper);
    canvas.fill_rect(229, 29, 13, 1, kShade);
    canvas.fill_triangle(240, 26, 240, 32, 245, 29, kShade);
    dot(canvas, 252, 25, true, kShade, kPaper);
  } else if (canvas.touches(22, 15)) {
    // Stessa regola, letta come sui monitor: chiaro su scuro, e da destra a sinistra.
    canvas.fill_rect(208, 22, 64, 15, kScreenOff);
    dot(canvas, 210, 25, true, kPaper, kScreenOff);
    canvas.fill_rect(230, 29, 13, 1, kPaper);
    canvas.fill_triangle(230, 26, 230, 32, 225, 29, kPaper);
    dot(canvas, 252, 25, false, kPaper, kScreenOff);
    canvas.fill_rect(208, 34, 23, 1, kScreenOn);
    canvas.fill_rect(246, 23, 26, 1, kScreenOn);
  }
  poster(canvas, 300, 5);
}

void draw_aula_objects(engine::Canvas& canvas, int min_y, int max_y, const AulaState& state) {
  if (88 >= min_y && 88 < max_y) engine::draw_image(canvas, gen::img::images_aula_lectern, 128, 56);
  for (int row = 0; row < 4; ++row) {
    const int base = 128 + row * 48;
    if (base < min_y || base >= max_y) continue;
    for (int side = 0; side < 2; ++side) {
      desk(canvas, row, side, state.pc_on[static_cast<std::size_t>(row * 2 + side)]);
    }
  }
  if (320 >= min_y && 320 < max_y) south_wall(canvas);
}

}  // namespace game
