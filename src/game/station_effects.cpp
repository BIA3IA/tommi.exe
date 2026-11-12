#include "station_effects.h"

#include <algorithm>

#include "../engine/font.h"
#include "../engine/image.h"

namespace game {
namespace {

constexpr uint16_t rgb(int r, int g, int b) {
  return static_cast<uint16_t>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

constexpr uint16_t kFloor = 0x2107;
constexpr uint16_t kSeam = 0x18C5;
constexpr uint16_t kSheen = 0x2949;
constexpr uint16_t kStrip = rgb(44, 44, 66);
constexpr uint16_t kCurb = rgb(132, 132, 140);
constexpr uint16_t kCurbLight = rgb(176, 176, 184);
constexpr uint16_t kBallast = rgb(36, 32, 38);
constexpr uint16_t kStone = rgb(62, 56, 60);
constexpr uint16_t kSleeper = rgb(74, 52, 40);
constexpr uint16_t kWall = 0x1084;
constexpr uint16_t kWallTop = rgb(40, 34, 48);
constexpr uint16_t kTrim = 0x6248;
constexpr uint16_t kWoodLight = 0x9BD1;
constexpr uint16_t kIron = rgb(52, 84, 72);
constexpr uint16_t kIronLight = rgb(96, 136, 116);
constexpr uint16_t kIronDark = rgb(26, 40, 36);
constexpr uint16_t kMetal = 0x8410;
constexpr uint16_t kCream = 0xCE57;
constexpr uint16_t kInk = rgb(24, 20, 28);
constexpr uint16_t kAmber = 0xED67;
constexpr uint16_t kGlass = 0x19CD;
constexpr uint16_t kRain = 0x6BD4;
constexpr uint16_t kEnamel = rgb(24, 64, 140);
constexpr int kClearTicks = 90;
constexpr int kTrainArrivalTicks = 72;
constexpr int kTrainDoorTicks = 18;
constexpr int kPosts[] = {48, 176, 304, 432};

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

using engine::Font;

void floor(engine::Canvas& canvas) {
  canvas.fill_rect(0, 60, 480, 260, kFloor);
  // Lastre sfalsate a passo 64: la fascia degli orologi resta identica a sinistra e a destra.
  for (int y = 64; y < 288; y += 32) {
    if (!canvas.touches(y, 32)) continue;
    canvas.fill_rect(0, y, 480, 1, kSeam);
    for (int x = 32 + (y / 32 % 2) * 32; x < 448; x += 64) canvas.fill_rect(x, y, 1, 32, kSeam);
    if (y < 96) continue;
    for (int x = 40 + (y * 7) % 48; x < 440; x += 96) {
      canvas.fill_rect(x, y + 11, 22, 1, kSheen);
      canvas.fill_rect(x + 6, y + 14, 12, 1, kSheen);
    }
  }
}

void tracks(engine::Canvas& canvas) {
  if (!canvas.touches(0, 32)) return;
  canvas.fill_rect(0, 0, 480, 28, kBallast);
  for (int x = 3; x < 480; x += 7) canvas.fill_rect(x, (x * 5) % 26, 2, 1, kStone);
  for (int x = 4; x < 480; x += 16) {
    canvas.fill_rect(x, 3, 8, 23, kSleeper);
    canvas.fill_rect(x, 3, 8, 1, 0x7B0C);
  }
  for (int y : {7, 21}) {
    canvas.fill_rect(0, y, 480, 3, kMetal);
    canvas.fill_rect(0, y, 480, 1, 0xBDF7);
  }
}

void platform_edge(engine::Canvas& canvas) {
  if (!canvas.touches(26, 38)) return;
  canvas.fill_rect(0, 27, 480, 1, kInk);
  canvas.fill_rect(0, 28, 480, 4, kCurb);
  canvas.fill_rect(0, 28, 480, 1, kCurbLight);
  canvas.fill_rect(0, 32, 480, 28, kStrip);
  // Linea gialla di sicurezza con i rilievi tattili: oltre non si cammina.
  canvas.fill_rect(0, 57, 480, 4, kAmber);
  for (int x = 1; x < 480; x += 4) canvas.fill_rect(x, 58, 2, 2, 0xC4A4);
  canvas.fill_rect(0, 61, 480, 1, kSeam);
}

void canopy(engine::Canvas& canvas) {
  for (int x : kPosts) {
    canvas.fill_rect(x - 3, 34, 6, 56, kIron);
    canvas.fill_rect(x - 2, 34, 1, 56, kIronLight);
    canvas.fill_rect(x + 2, 34, 1, 56, kIronDark);
    canvas.fill_rect(x - 6, 89, 12, 6, kIronDark);
    canvas.fill_rect(x - 6, 89, 12, 1, kIronLight);
    line(canvas, x - 3, 40, x - 10, 35, kIron);
    line(canvas, x + 2, 40, x + 9, 35, kIron);
  }
  canvas.fill_rect(36, 32, 408, 4, kIron);
  canvas.fill_rect(36, 32, 408, 1, kIronLight);
  canvas.fill_rect(36, 35, 408, 1, kIronDark);
  for (int x = 40; x < 444; x += 12) canvas.fill_rect(x, 33, 1, 1, kIronDark);
}

void board(engine::Canvas& canvas, int x, const char* destination, bool doodle) {
  if (!canvas.touches(36, 24)) return;
  canvas.fill_rect(x + 16, 36, 2, 4, kIronDark);
  canvas.fill_rect(x + 78, 36, 2, 4, kIronDark);
  canvas.fill_rect(x + 4, 39, 88, 20, kIronDark);
  canvas.fill_rect(x + 4, 39, 88, 1, kIronLight);
  canvas.fill_rect(x + 6, 41, 84, 16, rgb(10, 10, 16));
  Font::draw_centered(canvas, x + 4, 88, 45, destination, kAmber);
  if (doodle) {
    canvas.fill_rect(x + 82, 50, 1, 1, kMetal);
    canvas.fill_rect(x + 85, 50, 1, 1, kMetal);
    canvas.fill_rect(x + 82, 51, 4, 3, kMetal);
  }
}

// Le ore sono sempre "e undici": la lancetta corta è un poco oltre l'ora, la lunga sugli 11 minuti.
constexpr int kHourX[] = {0, 3, 5, 5, 4, 2, 0, -3, -5, -5, -4, -2};
constexpr int kHourY[] = {-5, -4, -2, 0, 3, 5, 5, 4, 2, 0, -3, -5};

void clock(engine::Canvas& canvas, int x, int hour, int phase, bool running, bool diamond) {
  if (!canvas.touches(58, 38)) return;
  const int cx = x + 16, cy = 80;
  canvas.fill_rect(cx, 58, 2, 12, kIronDark);
  // Mezza larghezza delle righe di un disco di raggio 11.
  constexpr int half[] = {11, 11, 11, 11, 10, 10, 9, 9, 8, 7, 5, 3};
  for (int dy = -11; dy <= 11; ++dy) {
    const int h = half[dy < 0 ? -dy : dy];
    canvas.fill_rect(cx + 1 - h, cy + dy, 2 * h, 1, kIronDark);
    if (dy > -11 && dy < 11) {
      const int face = half[dy < 0 ? -dy : dy] - 1;
      canvas.fill_rect(cx + 1 - face, cy + dy, 2 * face, 1, kCream);
    }
  }
  canvas.fill_rect(cx - 10, cy - 9, 1, 1, kIronLight);
  canvas.fill_rect(cx, cy - 9, 2, 2, kMetal);
  canvas.fill_rect(cx, cy + 8, 2, 2, kMetal);
  canvas.fill_rect(cx - 8, cy, 2, 2, kMetal);
  canvas.fill_rect(cx + 8, cy, 2, 2, kMetal);
  // Sotto il 12, dove nessuna lancetta arriva: così resta sempre visibile.
  if (diamond) {
    canvas.fill_rect(cx, cy - 10, 2, 1, 0x7DFF);
    canvas.fill_rect(cx - 1, cy - 9, 4, 1, 0x2B7F);
    canvas.fill_rect(cx, cy - 8, 2, 1, 0x1A5B);
  }
  line(canvas, cx, cy, cx + kHourX[hour], cy + kHourY[hour], kWall);
  line(canvas, cx + 1, cy, cx + 1 + kHourX[hour], cy + kHourY[hour], kWall);
  line(canvas, cx, cy, cx + 8, cy - 4, kWall);
  if (running) {
    constexpr int hand_x[] = {0, 6, 9, 6, 0, -6, -9, -6};
    constexpr int hand_y[] = {-9, -6, 0, 6, 9, 6, 0, -6};
    line(canvas, cx, cy, cx + hand_x[phase % 8], cy + hand_y[phase % 8], 0xB28A);
  }
  canvas.fill_rect(cx, cy, 2, 2, running ? kAmber : kWall);
}

// La pozzanghera sotto l'orologio di destra non lo riflette com'è adesso: ricorda che ora segnava
// quando il tempo si è fermato. È acqua, non un oggetto: niente bordo scuro attorno al quadrante,
// solo un riflesso spento, capovolto (gancio sotto, minuti verso il basso) e spezzato dalle
// increspature. Le lancette restano dritte, sennò l'ora non si legge più.
void clock_puddle(engine::Canvas& canvas, uint32_t ticks, bool raining) {
  if (!canvas.touches(100, 36)) return;
  constexpr uint16_t kShore = rgb(60, 72, 108);
  constexpr uint16_t kDeep = rgb(16, 24, 46);
  constexpr uint16_t kWater = rgb(28, 42, 74);
  constexpr uint16_t kFace = rgb(84, 98, 126);
  constexpr uint16_t kFaceEdge = rgb(58, 72, 102);
  constexpr uint16_t kHand = rgb(24, 32, 56);
  constexpr uint16_t kTick = rgb(44, 56, 86);
  constexpr uint16_t kRipple = rgb(104, 128, 168);
  constexpr int left[] = {359, 351, 349, 348, 344, 342, 343, 341, 339, 341, 343, 343, 343, 348, 349, 351, 359};
  constexpr int right[] = {379, 387, 389, 390, 394, 396, 396, 396, 399, 397, 395, 396, 395, 391, 389, 388, 380};
  for (int row = 0; row < 17; ++row) {
    const int y = 100 + row * 2;
    canvas.fill_rect(left[row], y, right[row] - left[row], 2, kWater);
    canvas.fill_rect(left[row], y, 1, 2, kShore);
    canvas.fill_rect(right[row] - 1, y, 1, 2, kDeep);
  }
  canvas.fill_rect(355, 99, 20, 1, kShore);
  canvas.fill_rect(362, 134, 14, 1, kDeep);

  constexpr int cx = StationEffects::kPuddleX, cy = StationEffects::kPuddleY;
  // L'acqua ondeggia: ogni riga del quadrante è spostata di poco, il bordo trema.
  constexpr int half[] = {8, 8, 8, 8, 7, 7, 6, 5, 4};
  constexpr int wobble[] = {0, 0, 1, 0, 0, 0, -1, 0};
  const int phase = raining ? static_cast<int>(ticks / 10) : 0;
  for (int dy = -8; dy <= 8; ++dy) {
    const int h = half[dy < 0 ? -dy : dy];
    const int shift = wobble[(dy + 8 + phase) % 8];
    const bool rim = dy == -8 || dy == 8;
    canvas.fill_rect(cx + 1 - h + shift, cy + dy, 2 * h, 1, rim ? kFaceEdge : kFace);
    canvas.fill_rect(cx + 1 - h + shift, cy + dy, 1, 1, kFaceEdge);
    canvas.fill_rect(cx + h + shift, cy + dy, 1, 1, kFaceEdge);
  }
  // Il gancio sotto e il 12 in basso: è da qui che si capisce che è capovolto.
  canvas.fill_rect(cx, cy + 9, 2, 5, kFaceEdge);
  canvas.fill_rect(cx, cy + 6, 2, 2, kTick);
  canvas.fill_rect(cx, cy - 7, 2, 2, kTick);
  canvas.fill_rect(cx - 7, cy, 2, 2, kTick);
  canvas.fill_rect(cx + 7, cy, 2, 2, kTick);
  const int hour = StationEffects::kPuddleHour;
  // La corta più grossa della lunga: alle otto e undici stanno quasi in fila, e si distinguono così.
  line(canvas, cx, cy, cx + kHourX[hour], cy - kHourY[hour], kHand);
  line(canvas, cx + 1, cy, cx + 1 + kHourX[hour], cy - kHourY[hour], kHand);
  line(canvas, cx, cy - 1, cx + kHourX[hour], cy - 1 - kHourY[hour], kHand);
  line(canvas, cx, cy, cx + 7, cy + 3, kHand);
  canvas.fill_rect(cx, cy, 2, 2, kHand);
  // Increspature che tagliano il riflesso lontano dalle lancette.
  canvas.fill_rect(cx - 7, cy - 5, 5, 1, kWater);
  canvas.fill_rect(cx + 3, cy - 6, 4, 1, kRipple);
  canvas.fill_rect(cx - 5, cy + 6, 4, 1, kRipple);
  canvas.fill_rect(cx + 4, cy + 7, 5, 1, kWater);
  canvas.fill_rect(346, 108, 6, 1, kRipple);
  canvas.fill_rect(386, 126, 6, 1, kRipple);
  canvas.fill_rect(381, 104, 3, 1, rgb(150, 172, 206));
  if (!raining) return;
  const int r = static_cast<int>((ticks / 6) % 4);
  const int rx = 388, ry = 114;
  canvas.fill_rect(rx - 1 - r * 2, ry - r, 2 + r * 4, 1, kRipple);
  canvas.fill_rect(rx - 1 - r * 2, ry + r + 1, 2 + r * 4, 1, rgb(70, 96, 140));
}

void post_signs(engine::Canvas& canvas) {
  if (!canvas.touches(44, 46)) return;
  // Il numero del binario, avvitato ai pali di testa.
  for (int x : {kPosts[0], kPosts[3]}) {
    canvas.fill_rect(x - 6, 44, 12, 12, kCream);
    canvas.fill_rect(x - 5, 45, 10, 10, kEnamel);
    engine::Font::draw_text(canvas, x - 1, 46, "1", kCream);
  }
  // Fascette metalliche: poster e orario sono legati ai pali, non appesi al vuoto.
  engine::draw_image(canvas, gen::img::images_station_poster, kPosts[1] - 12, 56);
  engine::draw_image(canvas, gen::img::images_station_timetable, kPosts[2] - 12, 56);
  for (int x : {kPosts[1], kPosts[2]}) {
    canvas.fill_rect(x - 13, 60, 26, 2, kMetal);
    canvas.fill_rect(x - 13, 83, 26, 2, kMetal);
  }
  // Sull'orario, il tempo che faceva a ogni arrivo: sole, pioggia, pioggia, sole. È la regola
  // che manca sul retro bagnato della scheda della pioggia (station.story).
  constexpr bool kRainy[] = {false, true, true, false};
  constexpr int kRowY[] = {67, 70, 74, 77};
  const int x = kPosts[2] + 1;
  for (int i = 0; i < 4; ++i) {
    const int y = kRowY[i];
    canvas.fill_rect(x, y - 1, 6, 4, rgb(226, 204, 158));
    if (kRainy[i]) {
      canvas.fill_rect(x + 1, y, 4, 1, rgb(96, 104, 124));
      canvas.fill_rect(x + 2, y - 1, 2, 1, rgb(96, 104, 124));
      canvas.fill_rect(x + 2, y + 2, 1, 1, kEnamel);
      canvas.fill_rect(x + 4, y + 1, 1, 1, kEnamel);
    } else {
      canvas.fill_rect(x + 2, y, 2, 2, rgb(224, 128, 24));
    }
  }
}

void walls(engine::Canvas& canvas) {
  canvas.fill_rect(0, 62, 32, 98, kWall);
  canvas.fill_rect(0, 224, 32, 96, kWall);
  canvas.fill_rect(448, 62, 32, 258, kWall);
  canvas.fill_rect(0, 288, 480, 32, kWall);
  canvas.fill_rect(0, 62, 32, 3, kWallTop);
  canvas.fill_rect(448, 62, 32, 3, kWallTop);
  canvas.fill_rect(26, 64, 3, 96, kTrim);
  canvas.fill_rect(26, 224, 3, 64, kTrim);
  canvas.fill_rect(451, 64, 3, 224, kTrim);
  canvas.fill_rect(32, 288, 416, 3, kTrim);
  canvas.fill_rect(32, 293, 416, 2, kWallTop);
  // Il varco ovest è lo stesso passaggio dell'HUB: pavimento continuo, solo gli stipiti.
  canvas.fill_rect(0, 160, 32, 64, kFloor);
  canvas.fill_rect(0, 192, 32, 1, kSeam);
  canvas.fill_rect(25, 160, 7, 4, kWoodLight);
  canvas.fill_rect(25, 220, 7, 4, kWoodLight);
}

void lost_property(engine::Canvas& canvas) {
  if (!canvas.touches(204, 52)) return;
  // Armadio a vetri contro il muro, con la sua targa smaltata in cima.
  canvas.fill_rect(32, 204, 64, 52, kInk);
  canvas.fill_rect(33, 204, 62, 20, kEnamel);
  canvas.draw_rect(34, 205, 60, 18, kCream);
  Font::draw_centered(canvas, 33, 62, 206, "OGGETTI", kCream);
  Font::draw_centered(canvas, 33, 62, 214, "SMARRITI", kCream);
  canvas.fill_rect(33, 224, 62, 31, kTrim);
  canvas.fill_rect(36, 225, 56, 28, rgb(20, 26, 36));
  engine::draw_image(canvas, gen::img::images_station_lost_property, 48, 224);
  canvas.fill_rect(63, 225, 2, 28, kTrim);
  for (int x : {38, 67}) canvas.fill_rect(x, 227, 1, 9, rgb(120, 150, 170));
  canvas.fill_rect(60, 238, 2, 4, kAmber);
  canvas.fill_rect(66, 238, 2, 4, kAmber);
}

void puddle(engine::Canvas& canvas, uint32_t ticks, bool raining) {
  if (!canvas.touches(256, 32)) return;
  // Acqua stesa sulle lastre: bordo frastagliato, riva più chiara, riflessi spezzati.
  constexpr int left[] = {71, 66, 62, 60, 61, 64, 62, 60, 63, 69, 78};
  constexpr int right[] = {82, 88, 94, 97, 96, 93, 95, 99, 100, 97, 89};
  constexpr uint16_t kShore = rgb(52, 62, 96);
  constexpr uint16_t kDeep = rgb(16, 24, 46);
  constexpr uint16_t kWater = rgb(28, 44, 78);
  for (int row = 0; row < 11; ++row) {
    const int y = 261 + row * 2;
    canvas.fill_rect(left[row], y, right[row] - left[row], 2, kWater);
    canvas.fill_rect(left[row], y, 1, 2, kShore);
    canvas.fill_rect(right[row] - 1, y, 1, 2, kDeep);
  }
  canvas.fill_rect(72, 260, 9, 1, kShore);
  canvas.fill_rect(66, 263, 5, 1, kShore);
  canvas.fill_rect(78, 283, 10, 1, kDeep);
  canvas.fill_rect(54, 278, 4, 2, kWater);
  canvas.fill_rect(54, 278, 4, 1, kShore);
  canvas.fill_rect(102, 268, 3, 2, kWater);
  // Il palo della pensilina e il cielo si specchiano a pezzi.
  canvas.fill_rect(77, 264, 2, 5, rgb(110, 140, 186));
  canvas.fill_rect(77, 271, 2, 4, rgb(90, 118, 166));
  canvas.fill_rect(77, 277, 2, 2, rgb(70, 96, 140));
  canvas.fill_rect(84, 266, 8, 1, rgb(150, 172, 206));
  canvas.fill_rect(67, 273, 5, 1, rgb(70, 96, 140));
  canvas.fill_rect(88, 278, 6, 1, rgb(60, 84, 128));
  canvas.fill_rect(90, 265, 2, 1, rgb(220, 232, 248));
  canvas.fill_rect(65, 269, 1, 1, rgb(220, 232, 248));
  if (!raining) return;
  const int r = static_cast<int>((ticks / 6) % 4);
  const int rx = 86, ry = 272;
  canvas.fill_rect(rx - 1 - r * 2, ry - r, 2 + r * 4, 1, rgb(140, 170, 210));
  canvas.fill_rect(rx - 1 - r * 2, ry + r + 1, 2 + r * 4, 1, rgb(90, 120, 170));
  canvas.fill_rect(rx - 2 - r * 2, ry, 1, 1 + r, rgb(90, 120, 170));
  canvas.fill_rect(rx + 1 + r * 2, ry, 1, 1 + r, rgb(90, 120, 170));
}

void billboard(engine::Canvas& canvas) {
  if (!canvas.touches(136, 48)) return;
  // Cartellone su due gambe, appoggiato sul pavimento.
  for (int x : {138, 194}) {
    canvas.fill_rect(x, 174, 4, 10, kMetal);
    canvas.fill_rect(x - 2, 182, 8, 2, kInk);
  }
  canvas.fill_rect(128, 136, 80, 40, kInk);
  canvas.fill_rect(129, 137, 78, 38, rgb(16, 90, 180));
  canvas.fill_rect(129, 137, 78, 2, rgb(80, 150, 230));
  canvas.fill_rect(129, 173, 78, 2, rgb(10, 56, 120));
  engine::draw_image(canvas, gen::img::images_polinetwork_logo_16, 132, 139);
  Font::draw_centered(canvas, 149, 55, 139, "ENTRA NEL", kCream);
  Font::draw_centered(canvas, 149, 55, 148, "TEAM IT DI", kCream);
  Font::draw_centered(canvas, 128, 80, 157, "POLINETWORK.", kAmber);
  Font::draw_centered(canvas, 128, 80, 166, "LINK IN BIO!", 0xFFFF);
}

enum class Machine { Weather, Ticket, Snack };

void machine(engine::Canvas& canvas, int y, const char* label, Machine kind, bool solved) {
  if (!canvas.touches(y, 32)) return;
  constexpr uint16_t body[] = {rgb(40, 70, 104), rgb(150, 34, 40), rgb(196, 110, 30)};
  constexpr uint16_t top[] = {rgb(70, 104, 140), rgb(196, 70, 70), rgb(232, 160, 70)};
  constexpr uint16_t plate[] = {rgb(214, 228, 240), kCream, rgb(36, 24, 20)};
  constexpr uint16_t text[] = {rgb(24, 52, 96), rgb(140, 24, 32), kAmber};
  const int k = static_cast<int>(kind);
  canvas.fill_rect(385, y + 4, 3, 27, kSeam);
  canvas.fill_rect(388, y + 2, 58, 29, body[k]);
  canvas.fill_rect(388, y + 2, 58, 2, top[k]);
  canvas.fill_rect(388, y + 30, 58, 1, kInk);
  canvas.fill_rect(390, y + 5, 54, 9, plate[k]);
  Font::draw_centered(canvas, 390, 54, y + 5, label, text[k]);
  if (kind == Machine::Weather) {
    canvas.fill_rect(391, y + 15, 30, 14, kInk);
    canvas.fill_rect(393, y + 16, 26, 12, kGlass);
    if (solved) {
      canvas.fill_rect(404, y + 19, 4, 6, kAmber);
      canvas.fill_rect(403, y + 20, 6, 4, kAmber);
      for (int d : {-1, 1}) {
        canvas.fill_rect(405 + d * 6, y + 21, 2, 2, kAmber);
        canvas.fill_rect(405, y + 21 + d * 5, 2, 1, kAmber);
      }
    } else {
      canvas.fill_rect(399, y + 18, 13, 4, 0xADB8);
      canvas.fill_rect(397, y + 19, 17, 3, 0xADB8);
      for (int x : {400, 405, 410}) canvas.fill_rect(x, y + 23, 1, 3, kRain);
    }
    for (int i = 0; i < 3; ++i) canvas.fill_rect(426 + i * 6, y + 18, 4, 3, i == 0 ? kAmber : kCream);
    canvas.fill_rect(426, y + 24, 16, 3, kInk);
  } else if (kind == Machine::Ticket) {
    canvas.fill_rect(391, y + 15, 20, 10, kInk);
    canvas.fill_rect(392, y + 16, 18, 8, rgb(30, 70, 40));
    engine::Font::draw_text(canvas, 393, y + 15, "--:--", rgb(120, 230, 140));
    for (int r = 0; r < 2; ++r) {
      for (int c = 0; c < 3; ++c) canvas.fill_rect(415 + c * 4, y + 16 + r * 4, 3, 3, kCream);
    }
    canvas.fill_rect(431, y + 16, 2, 6, kInk);
    canvas.fill_rect(392, y + 27, 18, 2, kInk);
    canvas.fill_rect(396, y + 26, 10, 4, kCream);
    canvas.fill_rect(398, y + 27, 6, 1, kAmber);
    canvas.fill_rect(436, y + 26, 8, 3, kInk);
  } else {
    canvas.fill_rect(391, y + 15, 36, 15, kInk);
    canvas.fill_rect(392, y + 16, 34, 13, rgb(24, 40, 52));
    constexpr uint16_t snacks[] = {rgb(220, 60, 60), rgb(240, 200, 60), rgb(80, 170, 90), rgb(90, 130, 220)};
    for (int r = 0; r < 2; ++r) {
      for (int c = 0; c < 5; ++c) {
        canvas.fill_rect(394 + c * 6, y + 17 + r * 6, 4, 4, snacks[(c + r * 2) % 4]);
      }
      canvas.fill_rect(393, y + 21 + r * 6, 32, 1, kMetal);
    }
    canvas.fill_rect(392, y + 16, 2, 13, rgb(120, 160, 190));
    for (int r = 0; r < 3; ++r) canvas.fill_rect(431, y + 16 + r * 4, 8, 3, kCream);
    canvas.fill_rect(441, y + 16, 2, 6, kInk);
  }
}

void market_stall(engine::Canvas& canvas) {
  if (!canvas.touches(182, 70)) return;
  // Bancarella del mercatino dell'usato: tenda a righe sopra, banco sotto, Bia davanti.
  canvas.fill_rect(322, 196, 92, 24, rgb(26, 22, 34));
  for (int x : {320, 413}) {
    canvas.fill_rect(x, 192, 3, 56, kTrim);
    canvas.fill_rect(x, 192, 1, 56, kWoodLight);
  }
  for (int i = 0; i < 8; ++i) {
    const uint16_t stripe = i % 2 ? kCream : rgb(170, 40, 44);
    canvas.fill_rect(318 + i * 12, 184, 12, 9, stripe);
    canvas.fill_rect(318 + i * 12 + 3, 193, 6, 2, stripe);
  }
  canvas.fill_rect(318, 184, 96, 1, kInk);
  canvas.fill_rect(318, 192, 96, 1, rgb(110, 30, 34));
  canvas.fill_rect(342, 195, 1, 3, kInk);
  canvas.fill_rect(389, 195, 1, 3, kInk);
  canvas.fill_rect(337, 197, 58, 11, rgb(70, 50, 34));
  canvas.fill_rect(338, 198, 56, 9, rgb(206, 176, 124));
  Font::draw_centered(canvas, 338, 56, 199, "MERCATINO", rgb(70, 40, 24));
  // Piano del banco: due Power Mac G5 in alluminio, RAM e un cavo arrotolato.
  canvas.fill_rect(320, 220, 96, 10, rgb(150, 100, 60));
  canvas.fill_rect(320, 220, 96, 1, rgb(196, 140, 90));
  for (int x = 330; x < 416; x += 24) canvas.fill_rect(x, 221, 1, 9, rgb(124, 82, 50));
  for (int x : {354, 369}) {
    canvas.fill_rect(x + 1, 226, 12, 2, rgb(80, 54, 34));
    canvas.fill_rect(x, 210, 12, 16, rgb(176, 180, 190));
    canvas.fill_rect(x, 210, 12, 1, rgb(220, 224, 230));
    canvas.fill_rect(x + 1, 211, 1, 14, rgb(214, 218, 226));
    canvas.fill_rect(x + 10, 211, 1, 14, rgb(214, 218, 226));
    for (int gy = 213; gy < 224; gy += 2) {
      for (int gx = x + 3; gx < x + 9; gx += 2) canvas.fill_rect(gx, gy, 1, 1, rgb(96, 100, 110));
    }
  }
  for (int y : {222, 226}) {
    canvas.fill_rect(388, y, 16, 3, rgb(40, 120, 60));
    for (int x = 389; x < 403; x += 4) canvas.fill_rect(x, y + 1, 2, 1, kInk);
    canvas.fill_rect(388, y + 2, 16, 1, kAmber);
  }
  canvas.draw_rect(327, 222, 10, 6, kInk);
  canvas.draw_rect(328, 223, 8, 4, rgb(60, 56, 54));
  canvas.fill_rect(337, 226, 4, 1, kInk);
  canvas.fill_rect(320, 230, 96, 18, rgb(38, 78, 58));
  for (int x = 326; x < 416; x += 12) canvas.fill_rect(x, 232, 1, 15, rgb(28, 58, 44));
  canvas.fill_rect(320, 230, 96, 1, rgb(60, 110, 84));
  canvas.fill_rect(320, 248, 96, 2, kInk);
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
    canvas.fill_rect(x + wheel, 25, 10, 3, kWall);
    canvas.fill_rect(x + wheel + 3, 25, 4, 2, kMetal);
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
  floor(canvas);
  tracks(canvas);
  if (train_started_) train(canvas, train_ticks_);
  platform_edge(canvas);
  walls(canvas);

  clock_puddle(canvas, ticks_, clearing_ticks_ < kClearTicks);

  puddle(canvas, ticks_, clearing_ticks_ < kClearTicks);
}

void StationEffects::draw_objects(engine::Canvas& canvas, int min_y, int max_y) const {
  const auto at = [=](int y) { return y >= min_y && y < max_y; };
  if (at(96)) {
    // Pensilina: la trave corre sopra la banchina, i pali scendono fino a terra
    // e tabelloni e orologi pendono dalla trave.
    canopy(canvas);
    board(canvas, 64, "MILANO", false);
    board(canvas, 192, "ZÜRICH", true);
    board(canvas, 320, "MILANO", false);
    clock(canvas, 96, clock_hour(0, clock_steps_[0]), 0, false, false);
    clock(canvas, 224, clock_hour(1, clock_steps_[1]), static_cast<int>((ticks_ / 15) % 8), solved_, true);
    clock(canvas, 352, clock_hour(2, clock_steps_[2]), 0, false, false);
    post_signs(canvas);
  }
  if (at(128)) machine(canvas, 96, "METEO", Machine::Weather, solved_);
  if (at(160)) {
    engine::draw_image(canvas, gen::img::images_station_bench, 32, 96);
    machine(canvas, 128, "BIGLIETTI", Machine::Ticket, solved_);
  }
  if (at(184)) billboard(canvas);
  if (at(192)) machine(canvas, 160, "SNACK", Machine::Snack, solved_);
  if (at(250)) market_stall(canvas);
  if (at(256)) {
    lost_property(canvas);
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
  }
}

void StationEffects::draw_foreground(engine::Canvas& canvas) const {
  const int drops = 28 * (kClearTicks - clearing_ticks_) / kClearTicks;
  for (int i = 0; i < drops; ++i) {
    const int x = static_cast<int>((static_cast<uint32_t>(i) * 83 + ticks_ * 3) % engine::Canvas::kWidth);
    const int y = 98 + static_cast<int>((static_cast<uint32_t>(i) * 47 + ticks_ * 7) % 210);
    if (!canvas.touches(y, 6)) continue;
    for (int d = 0; d < 6; ++d) {
      canvas.fill_rect(x - d / 2, y + d, 1, 1, kRain);
    }
  }
}

}  // namespace game
