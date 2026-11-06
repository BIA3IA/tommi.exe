#include "hub_scenery.h"

#include "../engine/font.h"
#include "../engine/image.h"

namespace game {
namespace {

constexpr uint16_t kFloor = 0x3105;
constexpr uint16_t kFloorSeam = 0x20C4;
constexpr uint16_t kFloorGrain = 0x3945;
constexpr uint16_t kWall = 0x3147;
constexpr uint16_t kWallShade = 0x18C4;
constexpr uint16_t kTrim = 0x6248;
constexpr uint16_t kWood = 0x6A8C;
constexpr uint16_t kWoodLight = 0x9BD1;
constexpr uint16_t kPaper = 0xDE58;
constexpr uint16_t kInk = 0x18C4;
constexpr uint16_t kBrass = 0xC44D;
constexpr uint16_t kBookLit = 0xF5CA;
constexpr uint16_t kClockLit = 0x6E57;
constexpr uint16_t kHeartLit = 0xEC94;
constexpr uint16_t kEyeLit = 0xB39F;
constexpr uint16_t kSealDim = 0x526B;

void seal(engine::Canvas& canvas, int x, int kind, bool lit) {
  const uint16_t colors[] = {kBookLit, kClockLit, kHeartLit, kEyeLit};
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
  } else if (kind == 2) {
    canvas.fill_rect(x + 4, 13, 5, 5, color);
    canvas.fill_rect(x + 11, 13, 5, 5, color);
    canvas.fill_rect(x + 5, 16, 10, 4, color);
    canvas.fill_rect(x + 7, 20, 6, 2, color);
    canvas.fill_rect(x + 9, 22, 2, 2, color);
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

void draw_hub_background(engine::Canvas& canvas, bool memory_1, bool memory_2, bool memory_3, bool memory_aula) {
  canvas.fill_rect(0, 0, 480, 320, kFloor);
  for (int y = 96; y < 288; y += 32) {
    if (!canvas.touches(y, 32)) continue;
    canvas.fill_rect(32, y, 416, 1, kFloorSeam);
    const int offset = (y / 32 % 2) * 64;
    for (int x = 32; x < 448; x += 32) {
      const int grain_y = y + 7 + (x / 32 % 3) * 6;
      canvas.fill_rect(x + 6, grain_y, 17, 1, kFloorGrain);
      canvas.fill_rect(x + 12, grain_y + 3, 9, 1, kFloorGrain);
    }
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

  canvas.fill_rect(32, 5, 416, 2, kTrim);
  canvas.fill_rect(32, 55, 416, 2, kWallShade);
  canvas.fill_rect(26, 64, 3, 96, kTrim);
  canvas.fill_rect(26, 224, 3, 64, kTrim);
  canvas.fill_rect(451, 64, 3, 224, kTrim);
  canvas.fill_rect(32, 294, 192, 2, kTrim);
  canvas.fill_rect(256, 294, 192, 2, kTrim);

  // Il varco ovest è calpestabile: niente anta né soglia che sembri chiuderlo.
  canvas.fill_rect(0, 160, 32, 64, kFloor);
  canvas.fill_rect(0, 169, 24, 1, kFloorSeam);
  canvas.fill_rect(0, 192, 32, 1, kFloorSeam);
  canvas.fill_rect(0, 210, 24, 1, kFloorSeam);
  canvas.fill_rect(25, 160, 7, 4, kWoodLight);
  canvas.fill_rect(25, 220, 7, 4, kWoodLight);
  door(canvas, 448, 160, 32, 64, memory_1, kClockLit);
  door(canvas, 224, 288, 32, 32, memory_aula, kEyeLit);
  engine::draw_image(canvas, gen::img::images_hub_aula_door, 160, 32);
  canvas.fill_rect(162, 33, 28, 10, kWallShade);
  engine::Font::draw_text(canvas, 164, 34, "AULA", kPaper);
  canvas.fill_rect(164, 61, 24, 3, memory_2 ? kHeartLit : kWallShade);

  engine::draw_image(canvas, gen::img::images_hub_rug, 160, 128);

  const bool ready = memory_1 && memory_2 && memory_aula && memory_3;
  door(canvas, 224, 32, 32, 32, ready, kEyeLit);
  const int count = static_cast<int>(memory_1) + static_cast<int>(memory_2) + static_cast<int>(memory_3) + static_cast<int>(memory_aula);
  const char* counts[] = {"0/4", "1/4", "2/4", "3/4", "4/4"};
  engine::Font::draw_text(canvas, 231, 52, counts[count], ready ? kPaper : kWoodLight);
  seal(canvas, 194, 0, memory_1);
  seal(canvas, 218, 1, memory_2);
  seal(canvas, 242, 2, memory_aula);
  seal(canvas, 266, 3, memory_3);

  engine::draw_image(canvas, gen::img::images_hub_shelf, 48, 8);
  engine::draw_image(canvas, gen::img::images_hub_lamp, 32, 24);
  engine::draw_image(canvas, gen::img::images_hub_lamp, 416, 24);
  engine::draw_image(canvas, gen::img::images_hub_bench, 32, 64);
  engine::draw_image(canvas, gen::img::images_hub_cushion, 96, 64);
  engine::draw_image(canvas, gen::img::images_hub_empty_bowl, 128, 64);
  engine::draw_image(canvas, gen::img::images_hub_mirror, 384, 32);
  engine::draw_image(canvas, gen::img::images_hub_terminal, 320, 32);
  engine::draw_image(canvas, gen::img::images_hub_window, 448, 96);
  engine::draw_image(canvas, gen::img::images_hub_tally, 0, 128);
  engine::draw_image(canvas, gen::img::images_hub_plant, 416, 256);

  // I cavi restano contro la parete; l'accesso frontale al terminale è libero.
  canvas.fill_rect(348, 64, 2, 9, kInk);
  canvas.fill_rect(348, 71, 89, 2, kInk);
  canvas.fill_rect(435, 71, 2, 62, kInk);
  canvas.fill_rect(408, 131, 29, 2, kInk);
  canvas.fill_rect(32, 282, 88, 2, kInk);
  engine::draw_image(canvas, gen::img::images_hub_tower, 352, 64);
  engine::draw_image(canvas, gen::img::images_hub_gpus, 352, 112);
  engine::draw_image(canvas, gen::img::images_hub_clutter, 48, 256);
}

}  // namespace game
