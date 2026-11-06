#include "hub_scenery.h"

#include "../engine/font.h"

namespace game {
namespace {

constexpr uint16_t kFloor = 0x3189;
constexpr uint16_t kFloorSeam = 0x2947;
constexpr uint16_t kWall = 0x39CA;
constexpr uint16_t kWallShade = 0x2106;
constexpr uint16_t kTrim = 0x62D0;
constexpr uint16_t kWood = 0x6A8C;
constexpr uint16_t kWoodLight = 0x9BD1;
constexpr uint16_t kPaper = 0xDE58;
constexpr uint16_t kInk = 0x18C4;
constexpr uint16_t kRug = 0x514D;
constexpr uint16_t kRugEdge = 0x8AF5;
constexpr uint16_t kBrass = 0xC44D;
constexpr uint16_t kBookLit = 0xF5CA;
constexpr uint16_t kClockLit = 0x6E57;
constexpr uint16_t kEyeLit = 0xB39F;
constexpr uint16_t kSealDim = 0x526B;

void seal(engine::Canvas& canvas, int x, int kind, bool lit) {
  const uint16_t colors[] = {kBookLit, kClockLit, kEyeLit};
  const uint16_t color = lit ? colors[kind] : kSealDim;
  canvas.fill_rect(x, 7, 20, 22, kWallShade);
  canvas.draw_rect(x, 7, 20, 22, lit ? color : kTrim);
  if (kind == 0) {
    canvas.fill_rect(x + 4, 12, 12, 11, color);
    canvas.fill_rect(x + 9, 12, 2, 11, kWallShade);
    canvas.fill_rect(x + 3, 22, 14, 2, color);
  } else if (kind == 1) {
    canvas.fill_rect(x + 6, 11, 8, 2, color);
    canvas.fill_rect(x + 3, 14, 2, 8, color);
    canvas.fill_rect(x + 15, 14, 2, 8, color);
    canvas.fill_rect(x + 6, 23, 8, 2, color);
    canvas.fill_rect(x + 9, 14, 2, 5, color);
    canvas.fill_rect(x + 10, 18, 4, 2, color);
  } else {
    canvas.fill_rect(x + 5, 13, 10, 2, color);
    canvas.fill_rect(x + 2, 16, 16, 4, color);
    canvas.fill_rect(x + 5, 21, 10, 2, color);
    canvas.fill_rect(x + 9, 14, 2, 8, kWallShade);
  }
}

void door(engine::Canvas& canvas, int x, int y, int w, int h, bool unlocked, uint16_t light) {
  canvas.fill_rect(x, y, w, h, kTrim);
  canvas.fill_rect(x + 3, y + 3, w - 6, h - 3, kWood);
  canvas.draw_rect(x + 6, y + 7, w - 12, h - 13, kWallShade);
  canvas.fill_rect(x + 7, y + 8, w - 14, 2, kWoodLight);
  canvas.fill_rect(x + w - 9, y + h / 2, 3, 3, unlocked ? light : kBrass);
  canvas.fill_rect(x + w - 8, y + h / 2 + 4, 1, 3, kInk);
  canvas.fill_rect(x + 3, y + h - 3, w - 6, 3, unlocked ? light : kWallShade);
}

}  // namespace

void draw_hub_background(engine::Canvas& canvas, bool memory_1, bool memory_2, bool memory_3) {
  canvas.fill_rect(0, 0, 480, 320, kFloor);
  for (int y = 96; y < 288; y += 32) {
    if (!canvas.touches(y, 32)) continue;
    canvas.fill_rect(32, y, 416, 1, kFloorSeam);
    const int offset = (y / 32 % 2) * 64;
    for (int x = 64 + offset; x < 448; x += 128) canvas.fill_rect(x, y, 1, 32, kFloorSeam);
  }

  canvas.fill_rect(0, 0, 480, 64, kWall);
  canvas.fill_rect(0, 0, 480, 4, kWallShade);
  canvas.fill_rect(32, 59, 416, 5, kWood);
  canvas.fill_rect(0, 0, 32, 160, kWallShade);
  canvas.fill_rect(0, 224, 32, 96, kWallShade);
  canvas.fill_rect(448, 0, 32, 320, kWallShade);
  canvas.fill_rect(0, 288, 480, 32, kWallShade);
  canvas.fill_rect(32, 288, 192, 4, kWood);
  canvas.fill_rect(256, 288, 192, 4, kWood);

  // The western gap is walkable; the other doors remain solid A interactions.
  canvas.fill_rect(0, 160, 32, 64, kInk);
  canvas.fill_rect(24, 160, 8, 4, kWoodLight);
  canvas.fill_rect(24, 220, 8, 4, kWoodLight);
  canvas.fill_rect(28, 164, 4, 56, kRugEdge);
  door(canvas, 448, 160, 32, 64, memory_1, kClockLit);
  door(canvas, 224, 288, 32, 32, memory_2, kEyeLit);

  canvas.fill_rect(160, 128, 160, 96, kRug);
  canvas.draw_rect(163, 131, 154, 90, kRugEdge);
  canvas.draw_rect(168, 136, 144, 80, 0x69D1);
  for (int x = 172; x < 316; x += 12) {
    canvas.fill_rect(x, 129, 4, 1, kBrass);
    canvas.fill_rect(x, 222, 4, 1, kBrass);
  }

  const bool ready = memory_1 && memory_2 && memory_3;
  door(canvas, 224, 32, 32, 32, ready, kEyeLit);
  const int count = static_cast<int>(memory_1) + static_cast<int>(memory_2) + static_cast<int>(memory_3);
  const char* counts[] = {"0/3", "1/3", "2/3", "3/3"};
  engine::Font::draw_text(canvas, 231, 52, counts[count], ready ? kPaper : kWoodLight);
  seal(canvas, 202, 0, memory_1);
  seal(canvas, 230, 1, memory_2);
  seal(canvas, 258, 2, memory_3);

  // Bia's bench occupies the two solid tiles directly below her spawn.
  canvas.fill_rect(32, 64, 64, 32, kWood);
  canvas.fill_rect(34, 65, 60, 4, kWoodLight);
  canvas.fill_rect(36, 72, 56, 3, kWallShade);
  canvas.fill_rect(36, 80, 56, 3, kWallShade);
  canvas.fill_rect(34, 88, 60, 5, 0x8AF5);
  canvas.fill_rect(32, 66, 4, 30, kWoodLight);
  canvas.fill_rect(92, 66, 4, 30, kWoodLight);

  // Soft cushion and polished bowl, both on their existing floor tiles.
  canvas.fill_rect(102, 72, 20, 16, kRugEdge);
  canvas.fill_rect(98, 76, 28, 8, kRugEdge);
  canvas.fill_rect(105, 72, 14, 2, 0xB39F);
  canvas.fill_rect(107, 78, 10, 5, kRug);
  canvas.fill_rect(133, 77, 22, 10, 0xA554);
  canvas.fill_rect(136, 74, 16, 3, kPaper);
  canvas.fill_rect(136, 77, 16, 5, kInk);
  canvas.fill_rect(139, 84, 10, 2, kPaper);

  // Mirror, terminal and window retain their original interaction rectangles.
  canvas.fill_rect(384, 32, 32, 32, kBrass);
  canvas.fill_rect(387, 35, 26, 26, 0x4B56);
  canvas.fill_rect(390, 37, 3, 18, 0x8D7C);
  canvas.fill_rect(394, 37, 14, 2, 0x8D7C);
  canvas.fill_rect(320, 32, 32, 32, kWood);
  canvas.fill_rect(323, 34, 26, 21, kInk);
  canvas.fill_rect(327, 38, 17, 2, memory_3 ? kEyeLit : kClockLit);
  canvas.fill_rect(327, 43, 12, 1, kTrim);
  canvas.fill_rect(327, 47, 15, 1, kTrim);
  canvas.fill_rect(324, 57, 24, 3, kWoodLight);
  canvas.fill_rect(448, 96, 32, 32, kWoodLight);
  canvas.fill_rect(451, 99, 29, 24, 0x4ACF);
  canvas.fill_rect(453, 111, 27, 4, 0x6BB1);
  canvas.fill_rect(456, 105, 12, 6, 0x630E);
  canvas.fill_rect(462, 102, 6, 9, 0x7B90);
  canvas.fill_rect(451, 99, 2, 24, 0xA554);
  canvas.fill_rect(464, 99, 2, 24, kWood);
  canvas.fill_rect(450, 124, 30, 4, kWoodLight);

  for (int group = 0; group < 2; ++group) {
    const int x = 5 + group * 12;
    for (int i = 0; i < 4; ++i) canvas.fill_rect(x + i * 3, 136, 1, 13, kTrim);
    canvas.fill_triangle(x, 146, x + 1, 148, x + 10, 135, kTrim);
  }

  canvas.fill_rect(424, 275, 18, 12, 0x9A8E);
  canvas.fill_rect(422, 272, 22, 4, kWoodLight);
  canvas.fill_rect(432, 260, 2, 13, 0x5BAA);
  canvas.fill_rect(423, 261, 10, 6, 0x5BAA);
  canvas.fill_rect(434, 257, 9, 6, 0x6C4D);
  canvas.fill_rect(426, 267, 8, 4, 0x6C4D);
  canvas.fill_rect(436, 264, 7, 5, 0x5BAA);
  canvas.fill_rect(427, 277, 12, 3, kPaper);
}

}  // namespace game
