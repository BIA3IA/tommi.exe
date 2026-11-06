#include "library_scenery.h"

#include "../engine/font.h"

namespace game {
namespace {

constexpr uint16_t kFloor = 0x3145;
constexpr uint16_t kSeam = 0x39A6;
constexpr uint16_t kInk = 0x18C3;
constexpr uint16_t kWood = 0x59C6;
constexpr uint16_t kWoodLight = 0x938B;
constexpr uint16_t kWoodDark = 0x3944;
constexpr uint16_t kBrass = 0xB40D;
constexpr uint16_t kPaper = 0xE6D5;
constexpr uint16_t kBookColors[] = {0x32A9, 0x7947, 0x5A4B, 0x83A8, 0x4248};

void shelf(engine::Canvas& canvas, int x, int width, int seed) {
  canvas.fill_rect(x, 0, width, 64, kWoodDark);
  for (int row = 0; row < 2; ++row) {
    const int top = row * 32;
    if (!canvas.touches(top, 32)) continue;
    canvas.fill_rect(x + 2, top + 3, width - 4, 24, kInk);
    for (int bx = x + 5, i = 0; bx + 6 < x + width - 2; bx += 10, ++i) {
      const int height = 15 + (i * 7 + row * 3 + seed) % 8;
      const int y = top + 26 - height;
      canvas.fill_rect(bx, y, 7, height, kBookColors[(i + row + seed) % 5]);
      canvas.fill_rect(bx + 1, y + 3, 5, 1, kBrass);
      canvas.fill_rect(bx + 2, y + height - 3, 3, 1, kPaper);
    }
    canvas.fill_rect(x, top + 28, width, 4, kWood);
    canvas.fill_rect(x, top + 28, width, 1, kWoodLight);
  }
  canvas.fill_rect(x, 0, 3, 64, kWood);
  canvas.fill_rect(x + width - 3, 0, 3, 64, kWood);
}

void witness(engine::Canvas& canvas, int x, const char* letter) {
  canvas.fill_rect(x + 3, 129, 26, 24, kWood);
  canvas.fill_rect(x + 5, 131, 22, 20, kPaper);
  engine::Font::draw_text(canvas, x + 10, 133, letter, kInk, 2);
  canvas.fill_rect(x + 14, 153, 4, 5, kWoodLight);
  canvas.fill_rect(x + 5, 157, 23, 3, kWoodDark);
}

void ledger(engine::Canvas& canvas, bool open) {
  canvas.fill_rect(224, 64, 32, 32, kWoodDark);
  canvas.fill_rect(225, 65, 30, 25, kWood);
  canvas.fill_rect(226, 66, 28, 1, kWoodLight);
  canvas.fill_rect(227, 90, 3, 6, kWoodDark);
  canvas.fill_rect(250, 90, 3, 6, kWoodDark);
  if (open) {
    canvas.fill_rect(227, 69, 26, 17, kInk);
    canvas.fill_rect(228, 68, 11, 16, kPaper);
    canvas.fill_rect(241, 68, 11, 16, kPaper);
    canvas.fill_rect(239, 69, 2, 17, kBrass);
    for (int y = 72; y < 81; y += 4) {
      canvas.fill_rect(230, y, 7, 1, kWoodDark);
      canvas.fill_rect(243, y, 7, 1, kWoodDark);
    }
  } else {
    canvas.fill_rect(227, 69, 26, 18, kInk);
    canvas.fill_rect(229, 69, 2, 18, 0x0000);
    canvas.fill_rect(232, 85, 19, 1, kPaper);
    engine::Font::draw_text(canvas, 235, 71, "?", kBrass);
    canvas.draw_rect(242, 77, 5, 5, kBrass);
    canvas.fill_rect(240, 80, 9, 6, kBrass);
    canvas.fill_rect(244, 82, 1, 2, kInk);
  }
}

}  // namespace

void draw_library_background(engine::Canvas& canvas, bool memory_1) {
  canvas.fill(kFloor);
  for (int y = 64; y < 288; y += 32) {
    if (!canvas.touches(y, 32)) continue;
    canvas.fill_rect(32, y, 416, 1, kSeam);
    for (int x = 32 + ((y / 32) % 2) * 48; x < 448; x += 96) {
      canvas.fill_rect(x, y + 1, 1, 31, kSeam);
    }
  }

  canvas.fill_rect(0, 0, 32, 320, kWoodDark);
  canvas.fill_rect(29, 64, 3, 224, kWoodLight);
  canvas.fill_rect(448, 0, 32, 160, kWoodDark);
  canvas.fill_rect(448, 224, 32, 96, kWoodDark);
  canvas.fill_rect(32, 288, 416, 32, kWoodDark);
  canvas.fill_rect(32, 288, 416, 3, kWoodLight);
  for (int x = 48; x < 448; x += 64) canvas.draw_rect(x, 297, 48, 15, kWood);

  shelf(canvas, 32, 160, 0);
  shelf(canvas, 192, 160, 2);
  shelf(canvas, 352, 64, 3);
  // Bia's existing feet are on this high shelf, with no ladder below it.
  canvas.fill_rect(416, 0, 32, 64, kWoodDark);
  canvas.fill_rect(420, 3, 24, 52, kInk);
  canvas.fill_rect(416, 58, 32, 6, kWood);
  canvas.fill_rect(416, 58, 32, 1, kWoodLight);

  canvas.fill_rect(355, 35, 26, 26, kWoodDark);
  canvas.fill_rect(359, 39, 18, 17, kBrass);
  canvas.fill_rect(362, 42, 12, 11, kInk);
  canvas.fill_rect(365, 45, 6, 5, kWoodLight);
  canvas.fill_rect(373, 55, 3, 2, 0x75B1);
  ledger(canvas, memory_1);
  witness(canvas, 96, "A");
  witness(canvas, 224, "B");
  witness(canvas, 352, "C");

  canvas.fill_rect(451, 67, 26, 27, kBrass);
  canvas.fill_rect(454, 70, 20, 21, kPaper);
  engine::Font::draw_text(canvas, 455, 73, "LOG", kInk);
  canvas.fill_rect(457, 85, 14, 1, kWoodLight);
  canvas.fill_rect(452, 99, 24, 26, kPaper);
  canvas.fill_rect(455, 102, 18, 1, kInk);
  canvas.fill_rect(455, 107, 14, 1, kWoodLight);
  canvas.fill_rect(455, 112, 17, 1, kWoodLight);
  canvas.fill_rect(455, 117, 11, 1, kWoodLight);
  canvas.fill_rect(451, 132, 26, 23, kBrass);
  canvas.fill_rect(455, 140, 18, 4, kInk);
  canvas.fill_rect(459, 143, 10, 7, kPaper);

  canvas.fill_rect(448, 160, 32, 64, kInk);
  canvas.fill_rect(448, 160, 3, 64, kWoodLight);
  canvas.fill_rect(451, 160, 29, 3, kBrass);
  canvas.fill_rect(451, 221, 29, 3, kBrass);
  canvas.fill_rect(477, 163, 3, 58, kWood);
  engine::Font::draw_text(canvas, 454, 177, "HUB", kPaper);
  canvas.fill_triangle(466, 192, 474, 198, 466, 204, kBrass);

  canvas.fill_rect(450, 226, 28, 60, kWood);
  for (int row = 0; row < 4; ++row) {
    for (int col = 0; col < 2; ++col) {
      const int x = 453 + col * 12, y = 229 + row * 13;
      canvas.fill_rect(x, y, 10, 11, kWoodDark);
      canvas.fill_rect(x + 2, y + 4, 6, 2, kBrass);
    }
  }
  canvas.fill_rect(35, 196, 27, 20, kWood);
  canvas.fill_rect(37, 200, 23, 12, kInk);
  for (int i = 0; i < 3; ++i) {
    canvas.fill_rect(39 + i * 7, 193 + i % 2, 5, 18, kBookColors[i]);
    canvas.fill_rect(40 + i * 7, 198, 3, 1, kBrass);
  }
  canvas.fill_rect(35, 214, 27, 3, kWoodLight);
  canvas.fill_rect(38, 219, 4, 4, kInk);
  canvas.fill_rect(55, 219, 4, 4, kInk);
}

}  // namespace game
