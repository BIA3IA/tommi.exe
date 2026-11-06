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
constexpr uint16_t kSideWall = 0x3127;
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

void seal(engine::Canvas& canvas, int x, int y, int kind, bool lit) {
  if (!canvas.touches(y, 22)) return;
  const uint16_t colors[] = {kBookLit, kClockLit, kHeartLit, kEyeLit};
  const uint16_t color = lit ? colors[kind] : kSealDim;
  canvas.fill_rect(x, y, 20, 22, kWallShade);
  canvas.draw_rect(x + 1, y + 1, 18, 20, kTrim);
  canvas.fill_rect(x + 3, y + 2, 14, 1, lit ? color : kWood);
  canvas.fill_rect(x + 17, y + 3, 1, 16, kWood);
  canvas.fill_rect(x + 3, y + 19, 14, 1, kInk);
  if (kind == 0) {
    canvas.fill_rect(x + 4, y + 6, 5, 10, color);
    canvas.fill_rect(x + 11, y + 6, 5, 10, color);
    canvas.fill_rect(x + 5, y + 5, 3, 1, color);
    canvas.fill_rect(x + 12, y + 5, 3, 1, color);
    canvas.fill_rect(x + 5, y + 8, 3, 1, kWallShade);
    canvas.fill_rect(x + 12, y + 10, 3, 1, kWallShade);
    canvas.fill_rect(x + 9, y + 7, 2, 10, kWood);
  } else if (kind == 1) {
    canvas.fill_rect(x + 6, y + 4, 8, 2, color);
    canvas.fill_rect(x + 4, y + 6, 2, 10, color);
    canvas.fill_rect(x + 14, y + 6, 2, 10, color);
    canvas.fill_rect(x + 6, y + 16, 8, 2, color);
    canvas.fill_rect(x + 9, y + 7, 2, 5, color);
    canvas.fill_rect(x + 10, y + 11, 3, 2, color);
  } else if (kind == 2) {
    canvas.fill_rect(x + 4, y + 6, 5, 5, color);
    canvas.fill_rect(x + 11, y + 6, 5, 5, color);
    canvas.fill_rect(x + 5, y + 9, 10, 4, color);
    canvas.fill_rect(x + 7, y + 13, 6, 2, color);
    canvas.fill_rect(x + 9, y + 15, 2, 2, color);
    if (lit) canvas.fill_rect(x + 5, y + 7, 2, 1, kPaper);
  } else {
    canvas.fill_rect(x + 7, y + 5, 6, 2, color);
    canvas.fill_rect(x + 4, y + 7, 3, 2, color);
    canvas.fill_rect(x + 13, y + 7, 3, 2, color);
    canvas.fill_rect(x + 3, y + 9, 14, 4, color);
    canvas.fill_rect(x + 4, y + 13, 3, 2, color);
    canvas.fill_rect(x + 13, y + 13, 3, 2, color);
    canvas.fill_rect(x + 7, y + 15, 6, 2, color);
    canvas.fill_rect(x + 9, y + 8, 2, 6, kWallShade);
  }
}

void barrier(engine::Canvas& canvas, int x, int y, int w, int h) {
  canvas.fill_rect(x, y, w, h, kBrass);
  for (int offset = 0; offset < (w > h ? w : h); offset += 8) {
    if (w > h) canvas.fill_rect(x + offset, y, 4, h, kInk);
    else canvas.fill_rect(x, y + offset, w, 4, kInk);
  }
}

// Le pareti laterali mostrano la faccia e lo spessore, così ciò che vi è appeso
// sta dentro la stanza e non sul bordo scuro dello schermo.
void side_wall(engine::Canvas& canvas, int x, bool right) {
  canvas.fill_rect(x, 0, 32, 288, kSideWall);
  canvas.fill_rect(right ? x + 27 : x, 0, 5, 288, kWallShade);
  canvas.fill_rect(right ? x + 26 : x + 5, 0, 1, 288, kTrim);
  canvas.fill_rect(right ? x : x + 26, 59, 6, 229, kWood);
  canvas.fill_rect(right ? x + 6 : x + 25, 59, 1, 229, kTrim);
  canvas.fill_rect(right ? x : x + 31, 0, 1, 59, kWallShade);
}

void power_mac(engine::Canvas& canvas) {
  constexpr int x = 416, y = 48;
  if (!canvas.touches(y, 48)) return;
  constexpr uint16_t metal = 0xBDF7;
  constexpr uint16_t edge = 0x8C51;
  constexpr uint16_t light = 0xDEDB;
  canvas.fill_rect(x + 2, y + 1, 28, 46, kInk);
  canvas.fill_rect(x + 3, y + 7, 26, 35, metal);
  canvas.fill_rect(x + 3, y + 7, 26, 2, light);
  canvas.fill_rect(x + 3, y + 9, 2, 31, light);
  canvas.fill_rect(x + 21, y + 9, 8, 32, edge);
  canvas.fill_rect(x + 22, y + 11, 7, 2, kInk);  // lettore ottico sul frontale
  canvas.fill_rect(x + 24, y + 17, 2, 2, light);
  canvas.fill_rect(x + 24, y + 21, 1, 2, kInk);
  for (int vent_y = 26; vent_y < 39; vent_y += 2) {
    for (int vent_x = 23; vent_x < 29; vent_x += 2) canvas.fill_rect(x + vent_x, y + vent_y, 1, 1, kInk);
  }
  // Le maniglie sono aperte sopra e sotto il case, non buchi nella fiancata.
  for (int handle = 0; handle < 2; ++handle) {
    const int handle_x = handle ? 21 : 3;
    canvas.fill_rect(x + handle_x, y + 1, 8, 2, light);
    canvas.fill_rect(x + handle_x, y + 1, 2, 7, edge);
    canvas.fill_rect(x + handle_x + 6, y + 1, 2, 7, edge);
    canvas.fill_rect(x + handle_x, y + 42, 2, 5, edge);
    canvas.fill_rect(x + handle_x + 6, y + 42, 2, 5, edge);
    canvas.fill_rect(x + handle_x, y + 45, 8, 2, light);
  }
  canvas.fill_rect(x + 11, y + 24, 6, 5, edge);
  canvas.fill_rect(x + 12, y + 23, 2, 7, edge);
  canvas.fill_rect(x + 15, y + 23, 2, 7, edge);
  canvas.fill_rect(x + 16, y + 24, 2, 2, metal);
  canvas.fill_rect(x + 14, y + 21, 2, 2, edge);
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
  canvas.fill_rect(32, 5, 416, 2, kTrim);
  canvas.fill_rect(32, 55, 416, 2, kWallShade);
  side_wall(canvas, 0, false);
  side_wall(canvas, 448, true);
  canvas.fill_rect(0, 288, 480, 32, kWallShade);
  canvas.fill_rect(32, 288, 192, 4, kWood);
  canvas.fill_rect(256, 288, 192, 4, kWood);
  canvas.fill_rect(32, 294, 192, 2, kTrim);
  canvas.fill_rect(256, 294, 192, 2, kTrim);

  // Il varco ovest è calpestabile: niente anta né soglia che sembri chiuderlo.
  canvas.fill_rect(0, 160, 32, 64, kFloor);
  canvas.fill_rect(0, 169, 24, 1, kFloorSeam);
  canvas.fill_rect(0, 192, 32, 1, kFloorSeam);
  canvas.fill_rect(0, 210, 24, 1, kFloorSeam);
  canvas.fill_rect(25, 160, 7, 4, kWoodLight);
  canvas.fill_rect(25, 220, 7, 4, kWoodLight);
  canvas.fill_rect(448, 160, 32, 64, kFloor);
  canvas.fill_rect(448, 192, 32, 1, kFloorSeam);
  canvas.fill_rect(448, 160, 7, 4, kWoodLight);
  canvas.fill_rect(448, 220, 7, 4, kWoodLight);
  if (!memory_1) barrier(canvas, 454, 164, 5, 56);

  canvas.fill_rect(224, 288, 32, 32, kFloor);
  canvas.fill_rect(222, 288, 3, 32, kWoodLight);
  canvas.fill_rect(255, 288, 3, 32, kWoodLight);
  if (!memory_aula) barrier(canvas, 228, 296, 24, 5);

  engine::draw_image(canvas, gen::img::images_hub_aula_door, 160, 0);
  if (memory_2) {
    // L'aula si sblocca accendendo la luce dietro l'oblò e sotto l'anta.
    canvas.fill_rect(170, 23, 4, 12, kBookLit);
    canvas.fill_rect(170, 27, 4, 1, kBrass);
    canvas.fill_rect(170, 31, 4, 1, kBrass);
    canvas.fill_rect(166, 61, 20, 1, kBookLit);
  } else {
    barrier(canvas, 164, 45, 24, 5);
  }

  engine::draw_image(canvas, gen::img::images_hub_rug, 160, 128);
  engine::draw_image(canvas, gen::img::images_hub_final_door, 216, 0);
  const bool ready = memory_1 && memory_2 && memory_aula && memory_3;
  if (ready) {
    canvas.fill_rect(222, 61, 36, 1, kEyeLit);
    canvas.fill_rect(226, 64, 28, 1, kEyeLit);
  }
  const int count = static_cast<int>(memory_1) + static_cast<int>(memory_2) +
                    static_cast<int>(memory_3) + static_cast<int>(memory_aula);
  const char* counts[] = {"0/4", "1/4", "2/4", "3/4", "4/4"};
  canvas.fill_rect(226, 36, 28, 12, kWallShade);
  canvas.draw_rect(226, 36, 28, 12, ready ? kBrass : kTrim);
  engine::Font::draw_text(canvas, 231, 38, counts[count], kPaper);
  seal(canvas, 194, 3, 0, memory_1);
  seal(canvas, 194, 29, 1, memory_2);
  seal(canvas, 268, 3, 2, memory_aula);
  seal(canvas, 268, 29, 3, memory_3);

  engine::draw_image(canvas, gen::img::images_hub_shelf, 48, 8);
  engine::draw_image(canvas, gen::img::images_hub_lamp, 32, 24);
  engine::draw_image(canvas, gen::img::images_hub_bench, 32, 64);
  engine::draw_image(canvas, gen::img::images_hub_cushion, 96, 64);
  engine::draw_image(canvas, gen::img::images_hub_empty_bowl, 128, 64);
  canvas.fill_rect(399, 8, 2, 10, kBrass);
  canvas.fill_rect(398, 7, 4, 2, kWoodLight);
  engine::draw_image(canvas, gen::img::images_hub_mirror, 384, 16);
  engine::draw_image(canvas, gen::img::images_hub_desk, 304, 48);
  engine::draw_image(canvas, gen::img::images_hub_terminal, 320, 24);
  engine::draw_image(canvas, gen::img::images_hub_tally, 6, 130);
  canvas.fill_rect(426, 280, 14, 3, kFloorSeam);
  engine::draw_image(canvas, gen::img::images_hub_plant, 416, 250);

  // I cavi sono piatti e seguono il battiscopa, senza attraversare i varchi.
  canvas.fill_rect(346, 55, 2, 7, kInk);
  canvas.fill_rect(346, 60, 72, 2, kInk);
  canvas.fill_rect(32, 282, 80, 2, kInk);
  canvas.fill_rect(110, 276, 2, 8, kInk);
  power_mac(canvas);
  engine::draw_image(canvas, gen::img::images_hub_gpus, 384, 104, {0, 0, 32, 16});
  engine::draw_image(canvas, gen::img::images_hub_gpus, 412, 116, {32, 0, 32, 16});
  engine::draw_image(canvas, gen::img::images_hub_gpus, 372, 138, {0, 16, 32, 16});
  engine::draw_image(canvas, gen::img::images_hub_gpus, 412, 144, {32, 16, 32, 16});
  engine::draw_image(canvas, gen::img::images_hub_clutter, 48, 256);
}

}  // namespace game
