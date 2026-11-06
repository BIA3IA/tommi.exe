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

void desk(engine::Canvas& canvas, int row, int side, bool on) {
  const int x = side ? 288 : 64;
  const int y = 96 + row * 48;
  if (!canvas.touches(y, 32)) return;
  engine::draw_image(canvas, gen::img::images_aula_desk, x, y);
  canvas.fill_rect(x + 25, y + 3, 52, 9, on ? kScreenOn : kScreenOff);
  if (on) {
    canvas.fill_rect(x + 29, y + 5, 17, 1, kPaper);
    canvas.fill_rect(x + 29, y + 8, 34, 1, kPaper);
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
