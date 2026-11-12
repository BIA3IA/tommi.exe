#include "hub_scenery.h"

#include <cmath>
#include <cstdlib>
#include <iterator>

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
// Libro, orologio, cuore, occhio: i quattro sigilli, ripresi dalle luci dell'albero.
constexpr uint16_t kSealColors[] = {kBookLit, kClockLit, kHeartLit, kEyeLit};
// Il blu del cartellone in stazione.
constexpr uint16_t kPoliBlue = 0x12D6;
constexpr uint16_t kPoliLight = 0x54BC;
constexpr uint16_t kPoliDark = 0x09CF;

void seal(engine::Canvas& canvas, int x, int y, int kind, bool lit) {
  if (!canvas.touches(y, 22)) return;
  const uint16_t color = lit ? kSealColors[kind] : kSealDim;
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

void polinetwork_plaque(engine::Canvas& canvas) {
  constexpr int x = 355, y = 12;
  canvas.fill_rect(x + 11, y - 6, 2, 2, kBrass);
  for (int i = 0; i < 5; ++i) {
    canvas.fill_rect(x + 10 - i * 2, y - 4 + i, 2, 1, kBrass);
    canvas.fill_rect(x + 12 + i * 2, y - 4 + i, 2, 1, kBrass);
  }
  canvas.fill_rect(x + 1, y + 32, 24, 1, kWallShade);
  canvas.fill_rect(x + 24, y + 1, 1, 32, kWallShade);
  canvas.fill_rect(x, y, 24, 32, kWood);
  canvas.fill_rect(x, y, 24, 1, kWoodLight);
  // Il logo è blu: su fondo blu resterebbe solo il bordo, quindi sta sulla carta.
  canvas.fill_rect(x + 2, y + 2, 20, 18, kPaper);
  engine::draw_image(canvas, gen::img::images_polinetwork_logo_16, x + 4, y + 3);
  canvas.fill_rect(x + 2, y + 20, 20, 10, kPoliBlue);
  canvas.fill_rect(x + 2, y + 20, 20, 1, kPoliLight);
  canvas.fill_rect(x + 2, y + 29, 20, 1, kPoliDark);
  engine::Font::draw_centered(canvas, x, 24, y + 21, "IT", kPaper);
}

// Il compressore portato fino a casa di Bia per soffiare la polvere dal Mac.
void compressor(engine::Canvas& canvas) {
  constexpr uint16_t kRed = 0xC985, kRedDark = 0x88E3, kRedLight = 0xEB0A;
  constexpr uint16_t kMotor = 0x5ACB, kRubber = 0x2104, kHose = 0xF604, kSteel = 0xBDF7;
  if (!canvas.touches(240, 40)) return;
  canvas.fill_rect(54, 278, 58, 2, kInk);
  // Serbatoio in piedi, con il gruppo motore e il manometro in cima.
  canvas.fill_rect(61, 247, 12, 1, kRedDark);
  canvas.fill_rect(59, 248, 16, 2, kRed);
  canvas.fill_rect(57, 250, 20, 27, kRed);
  canvas.fill_rect(59, 252, 3, 22, kRedLight);
  canvas.fill_rect(74, 250, 3, 27, kRedDark);
  canvas.fill_rect(57, 270, 20, 2, kRedDark);
  canvas.fill_rect(62, 242, 10, 6, kMotor);
  for (int x = 63; x < 72; x += 2) canvas.fill_rect(x, 243, 1, 4, kInk);
  canvas.fill_rect(72, 240, 7, 7, kInk);
  canvas.fill_rect(73, 241, 5, 5, kPaper);
  canvas.fill_rect(75, 242, 1, 3, kInk);
  canvas.fill_rect(57, 277, 4, 2, kRubber);
  canvas.fill_rect(73, 277, 4, 2, kRubber);
  // Tubo giallo arrotolato per terra, con la pistola in fondo.
  canvas.fill_rect(77, 262, 5, 2, kHose);
  canvas.fill_rect(80, 262, 2, 5, kHose);
  canvas.draw_rect(83, 266, 23, 11, kHose);
  canvas.draw_rect(86, 268, 17, 7, kHose);
  canvas.draw_rect(89, 270, 11, 3, kHose);
  canvas.fill_rect(106, 270, 5, 2, kSteel);
  canvas.fill_rect(108, 272, 2, 3, kRubber);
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

constexpr uint16_t kNeedleEdge = 0x1143;
constexpr uint16_t kNeedle = 0x22A6;
constexpr uint16_t kNeedleLight = 0x3BC8;
constexpr uint16_t kGold = 0xFE60;
constexpr uint16_t kGoldDim = 0x9300;
constexpr uint16_t kGoldPale = 0xFF96;
constexpr int kMirrorX = 384, kMirrorY = 16;
constexpr int kGlassX = 400, kGlassY = 32;

uint16_t half(uint16_t color) { return (color >> 1) & 0x7BEF; }

// Il vetro sono i pixel azzurri o chiari dentro l'ovale della cornice: le gemme blu stanno fuori.
bool glass(int px, int py) {
  const auto& image = gen::img::images_hub_mirror;
  if (px < 0 || py < 0 || px >= image.width || py >= image.height) return false;
  const uint8_t index = image.pixels[py * image.width + px];
  if (!index) return false;
  const int dx = 2 * px - 33, dy = 2 * py - 32;
  if (dx * dx * 361 + dy * dy * 400 > 400 * 361) return false;
  const uint16_t swapped = image.palette[index];
  const uint16_t color = static_cast<uint16_t>((swapped >> 8) | (swapped << 8));
  return (color & 0x1F) >= 20;
}

// Come fill_rect, ma solo sul vetro: il riflesso non sborda sulla cornice.
void glass_rect(engine::Canvas& canvas, int x, int y, int w, int h, uint16_t color) {
  for (int py = y; py < y + h; ++py) {
    if (!canvas.touches(py, 1)) continue;
    for (int px = x; px < x + w; ++px) {
      if (glass(px - kMirrorX, py - kMirrorY)) canvas.fill_rect(px, py, 1, 1, color);
    }
  }
}

void fill_glass(engine::Canvas& canvas, uint16_t color) { glass_rect(canvas, kMirrorX, kMirrorY, 32, 32, color); }

void ring_band(engine::Canvas& canvas, int cx, int cy, int r_in, int r_out, uint16_t color) {
  if (r_out <= 0 || !canvas.touches(cy - r_out, 2 * r_out + 1)) return;
  for (int dy = -r_out; dy <= r_out; ++dy) {
    if (!canvas.touches(cy + dy, 1)) continue;
    for (int dx = -r_out; dx <= r_out; ++dx) {
      const int d = 4 * (dx * dx + dy * dy);
      if (d >= (2 * r_in - 1) * (2 * r_in - 1) && d < (2 * r_out + 1) * (2 * r_out + 1)) {
        canvas.fill_rect(cx + dx, cy + dy, 1, 1, color);
      }
    }
  }
}

void sparkle(engine::Canvas& canvas, int x, int y, int arm, uint16_t core, uint16_t color) {
  canvas.fill_rect(x - arm, y, 2 * arm + 1, 1, color);
  canvas.fill_rect(x, y - arm, 1, 2 * arm + 1, color);
  canvas.fill_rect(x, y, 1, 1, core);
}

// Luci fatte a mano: cubetti 2×2 con lo spigolo chiaro, nei colori dei sigilli, che si accendono
// a onda lungo il filo. Accese hanno un alone, così sembrano avere un volume.
void tree(engine::Canvas& canvas, uint32_t ticks) {
  constexpr int x = kHubTreeX, y = kHubTreeY, cx = x + 16;
  if (!canvas.touches(y, kHubTreeH)) return;
  struct Tier { int top, bottom, from, to; };
  for (const Tier& tier : {Tier{19, 35, 5, 14}, Tier{11, 25, 3, 10}, Tier{4, 15, 1, 6}}) {
    for (int row = tier.top; row < tier.bottom; ++row) {
      const int hw = tier.from + (row - tier.top) * (tier.to - tier.from) / (tier.bottom - tier.top - 1);
      canvas.fill_rect(cx - hw - 1, y + row, 2 * hw + 2, 1, kNeedleEdge);
      if (row == tier.bottom - 1) {
        for (int px = -hw; px < hw; px += 2) canvas.fill_rect(cx + px, y + row, 1, 1, kNeedle);
        continue;
      }
      canvas.fill_rect(cx - hw, y + row, 2 * hw, 1, kNeedle);
      canvas.fill_rect(cx - hw, y + row, hw * 2 / 3, 1, kNeedleLight);
    }
  }
  canvas.fill_rect(cx - 2, y + 35, 4, 4, kWood);
  canvas.fill_rect(cx - 7, y + 39, 14, 9, kInk);
  canvas.fill_rect(cx - 6, y + 40, 12, 7, kWood);
  canvas.fill_rect(cx - 6, y + 40, 12, 1, kWoodLight);
  canvas.fill_rect(cx - 6, y + 43, 12, 1, kTrim);
  sparkle(canvas, cx, y + 2, 2, kPaper, kBookLit);

  struct Strand { int x0, y0, x1, y1; };
  const Strand strands[] = {{-4, 9, 4, 14}, {6, 16, -7, 23}, {-9, 26, 10, 33}};
  for (const auto& s : strands) {
    const int steps = std::abs(s.x1 - s.x0);
    for (int i = 0; i <= steps; ++i) {
      canvas.fill_rect(cx + s.x0 + (s.x1 > s.x0 ? i : -i), y + s.y0 + (s.y1 - s.y0) * i / steps, 1, 1, kNeedleEdge);
    }
  }
  struct Bulb { int dx, dy; };
  const Bulb bulbs[] = {{-3, 9}, {2, 12}, {4, 16}, {-1, 19}, {-6, 22}, {-8, 26}, {-3, 28}, {2, 30}, {7, 32}};
  const int wave = static_cast<int>(ticks / 6);
  for (int i = 0; i < static_cast<int>(std::size(bulbs)); ++i) {
    const int bx = cx + bulbs[i].dx, by = y + bulbs[i].dy;
    const uint16_t color = kSealColors[i % 4];
    if ((wave - i + 900) % 9 < 4) {
      canvas.fill_rect(bx - 1, by, 4, 2, half(color));
      canvas.fill_rect(bx, by - 1, 2, 4, half(color));
      canvas.fill_rect(bx, by, 2, 2, color);
      canvas.fill_rect(bx, by, 1, 1, kPaper);
    } else {
      canvas.fill_rect(bx, by, 2, 2, half(color));
      canvas.fill_rect(bx, by, 1, 1, color);
    }
  }
}

}  // namespace

void draw_hub_background(engine::Canvas& canvas, bool memory_1, bool memory_2, bool memory_3, bool memory_aula,
                         bool ring_seen) {
  canvas.fill_rect(0, 0, engine::Canvas::kWidth, engine::Canvas::kHeight, kFloor);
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
  engine::draw_image(canvas, gen::img::images_hub_cushion, 96, 64);
  engine::draw_image(canvas, gen::img::images_hub_empty_bowl, 128, 64);
  canvas.fill_rect(399, 8, 2, 10, kBrass);
  canvas.fill_rect(398, 7, 4, 2, kWoodLight);
  engine::draw_image(canvas, gen::img::images_hub_mirror, kMirrorX, kMirrorY);
  polinetwork_plaque(canvas);
  if (ring_seen) sparkle(canvas, 395, 36, 1, kGoldPale, kGoldDim);
  engine::draw_image(canvas, gen::img::images_hub_tally, 6, 130);
  canvas.fill_rect(426, 280, 14, 3, kFloorSeam);

  // I cavi sono piatti e seguono il battiscopa, senza attraversare i varchi.
  canvas.fill_rect(346, 55, 2, 7, kInk);
  canvas.fill_rect(346, 60, 72, 2, kInk);
  canvas.fill_rect(32, 282, 122, 2, kInk);
  canvas.fill_rect(110, 276, 2, 8, kInk);
  engine::draw_image(canvas, gen::img::images_hub_gpus, 384, 104, {0, 0, 32, 16});
  engine::draw_image(canvas, gen::img::images_hub_gpus, 412, 116, {32, 0, 32, 16});
  engine::draw_image(canvas, gen::img::images_hub_gpus, 372, 138, {0, 16, 32, 16});
  engine::draw_image(canvas, gen::img::images_hub_gpus, 412, 144, {32, 16, 32, 16});
}

void draw_hub_objects(engine::Canvas& canvas, int min_y, int max_y, uint32_t ticks) {
  const auto at = [=](int y) { return y >= min_y && y < max_y; };
  if (at(88)) {
    engine::draw_image(canvas, gen::img::images_hub_desk, 304, 48);
    engine::draw_image(canvas, gen::img::images_hub_terminal, 320, 24);
  }
  if (at(96)) {
    engine::draw_image(canvas, gen::img::images_hub_bench, 32, 64);
    power_mac(canvas);
  }
  // Entrando nell'aula Tommi passa sotto l'architrave: cartello, architrave e stipiti gli stanno davanti
  // finché è nella soglia (l'uscita finisce a y 76).
  if (at(77)) {
    engine::draw_image(canvas, gen::img::images_hub_aula_door, 160, 0, {0, 0, 32, 16});
    engine::draw_image(canvas, gen::img::images_hub_aula_door, 160, 16, {0, 16, 3, 46});
    engine::draw_image(canvas, gen::img::images_hub_aula_door, 189, 16, {29, 16, 3, 46});
  }
  if (at(280)) compressor(canvas);
  if (at(282)) engine::draw_image(canvas, gen::img::images_hub_plant, 416, 250);
  if (at(kHubTreeY + kHubTreeH)) tree(canvas, ticks);
}

void draw_hub_ring(engine::Canvas& canvas, int level, uint32_t ticks) {
  if (level <= 0 || !canvas.touches(0, 64)) return;
  fill_glass(canvas, level < 128 ? kGoldDim : kGold);
  const int r = 3 + 19 * level / 256;
  if (level >= 96) {
    ring_band(canvas, kGlassX, kGlassY, r - 2, r + 2, kGoldDim);
    ring_band(canvas, kGlassX, kGlassY, r - 1, r + 1, kGold);
  } else {
    ring_band(canvas, kGlassX, kGlassY, r, r, kGoldDim);
  }
  if (level >= 192) {
    ring_band(canvas, kGlassX, kGlassY, r, r, kGoldPale);
    ring_band(canvas, kGlassX, kGlassY, 0, 2, kGoldPale);
  }
  if (level < 128) return;
  // Otto punti di luce attorno all'anello, che gira piano.
  const float base = static_cast<float>(ticks % 1024) * 0.02f;
  for (int k = 0; k < 8; ++k) {
    const float angle = base + static_cast<float>(k) * 0.785398f;
    const int px = kGlassX + static_cast<int>(std::lround(std::cos(angle) * (r + 5)));
    const int py = kGlassY + static_cast<int>(std::lround(std::sin(angle) * (r + 5)));
    if (k % 2) canvas.fill_rect(px, py, 1, 1, kGold);
    else sparkle(canvas, px, py, level >= 192 ? 2 : 1, kGoldPale, kGold);
  }
}

void draw_mirror_halloween(engine::Canvas& canvas) {
  if (!canvas.touches(kMirrorY, 32)) return;
  constexpr uint16_t kReflection = 0x5A8F;
  constexpr uint16_t kHair = 0x6A25;
  constexpr uint16_t kHairDark = 0x4183;
  constexpr uint16_t kPaint = 0xEF7C;
  constexpr uint16_t kGlassShine = 0xFF9B;
  constexpr int x = kGlassX, y = kGlassY;
  fill_glass(canvas, kReflection);
  glass_rect(canvas, x - 7, y + 8, 14, 3, kInk);
  glass_rect(canvas, x - 2, y + 6, 4, 2, kPaint);
  glass_rect(canvas, x - 6, y - 9, 12, 5, kHair);
  glass_rect(canvas, x - 7, y - 6, 2, 6, kHairDark);
  glass_rect(canvas, x + 5, y - 6, 2, 6, kHairDark);
  glass_rect(canvas, x - 4, y - 10, 8, 1, kHairDark);
  glass_rect(canvas, x - 5, y - 4, 10, 10, kPaint);
  glass_rect(canvas, x - 4, y + 6, 8, 1, kPaint);
  // Ciuffo sulla fronte, come nello sprite di Tommi.
  glass_rect(canvas, x - 5, y - 4, 6, 1, kHair);
  glass_rect(canvas, x - 5, y - 3, 3, 1, kHair);
  glass_rect(canvas, x - 5, y - 4, 1, 3, kHairDark);
  // Il trucco: orbite, naso a cuore rovesciato, denti cuciti sulle labbra.
  glass_rect(canvas, x - 4, y - 1, 3, 3, kInk);
  glass_rect(canvas, x + 1, y - 1, 3, 3, kInk);
  glass_rect(canvas, x - 1, y + 2, 2, 1, kInk);
  glass_rect(canvas, x - 1, y + 3, 1, 1, kInk);
  glass_rect(canvas, x - 3, y + 4, 6, 1, kInk);
  for (int tooth = -3; tooth <= 2; tooth += 2) glass_rect(canvas, x + tooth, y + 3, 1, 3, kInk);
  glass_rect(canvas, x + 7, y - 5, 1, 1, kGlassShine);
  glass_rect(canvas, x + 8, y - 4, 1, 1, kGlassShine);
}

}  // namespace game
