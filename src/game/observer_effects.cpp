#include "observer_effects.h"

#include "../engine/color.h"
#include "../engine/font.h"
#include "../engine/image.h"

namespace game {
namespace {

constexpr uint16_t kCase = 0x2947;
constexpr uint16_t kEdge = 0x526C;
constexpr uint16_t kScreen = 0x0863;
constexpr uint16_t kSignal = 0x6D76;
// L'occhio va avanti e indietro tra l'arancione di Tommi e il viola di Bia.
struct EyePalette {
  uint16_t sclera, rim, edge, shade, stripe, scanline;
};
constexpr EyePalette kOrangeEye = {0xFDCC, 0xE383, 0x5942, 0x8AC7, 0xFCC6, 0xE50A};
constexpr EyePalette kPurpleEye = {0xC4BF, 0x923C, 0x38AB, 0x6A91, 0xBBDF, 0xAC1C};
constexpr int kTintTicks = 90;  // tre secondi per andare, tre per tornare
constexpr uint16_t kShine = 0xFFFC;
constexpr uint16_t kPurple = 0x7253;
constexpr uint16_t kMana = 0x4E7F;
constexpr uint16_t kManaDeep = 0x2B9C;
constexpr uint16_t kChannel = 0x0841;
constexpr uint16_t kDry = 0x3A0B;
constexpr uint16_t kPlate = 0x1905;
constexpr int kStepTicks = 3;
constexpr int kFlowTicks = 6 * kStepTicks + 16;
// I monitor a muro finiscono sulla linea del muro (y 64): sotto c'è pavimento calpestabile.
constexpr int kWallMonitorY = 26;

constexpr uint8_t kNorth = 1, kEast = 2, kSouth = 4, kWest = 8;
constexpr int kPipeCount = ObserverEffects::kPipeRows * ObserverEffects::kPipeCols;
constexpr int kSource = 12;  // in basso a sinistra, il mana entra da ovest (NAYRU)
constexpr int kSink = 3;     // in alto a destra, esce a est verso l'occhio
// Partenza (contatori a zero), riga per riga; 0 è la piastrella bruciata. Le piastrelle asciutte non
// contano: tra le 12 reti senza perdite solo una evita DIN e sta nei lampi.
constexpr uint8_t kPipeStart[kPipeCount] = {0, 6, 1, 9, 4, 9, 7, 6, 9, 11, 14, 8, 9, 4, 3, 12};
constexpr int kLocked = 12;  // avvitata accanto a NAYRU, col suo bollino blu
constexpr int kRed = 11;     // bollino di DIN: il mana di NAYRU non ci entra
constexpr uint16_t kDin = 0xE124, kFarore = 0x2E45;
constexpr int kBlinkTicks = 8, kPauseTicks = 48;
using gen::story::Counter;
// La piastrella bruciata (indice 0) non gira e non ha contatore: quella voce non viene mai letta.
constexpr Counter kPipeCounter[kPipeCount] = {
    Counter::C_pipe_0_1, Counter::C_pipe_0_1, Counter::C_pipe_0_2, Counter::C_pipe_0_3,
    Counter::C_pipe_1_0, Counter::C_pipe_1_1, Counter::C_pipe_1_2, Counter::C_pipe_1_3,
    Counter::C_pipe_2_0, Counter::C_pipe_2_1, Counter::C_pipe_2_2, Counter::C_pipe_2_3,
    Counter::C_pipe_3_0, Counter::C_pipe_3_1, Counter::C_pipe_3_2, Counter::C_pipe_3_3,
};

uint8_t rotate(uint8_t openings, int turns) {
  for (int i = 0; i < (turns & 3); ++i) openings = static_cast<uint8_t>(((openings << 1) | (openings >> 3)) & 15);
  return openings;
}

uint8_t opposite(uint8_t direction) { return rotate(direction, 2); }

// Indice della vicina in quella direzione, -1 fuori dalla griglia.
int neighbour(int index, uint8_t direction) {
  const int row = index / ObserverEffects::kPipeCols, col = index % ObserverEffects::kPipeCols;
  const int r = row + (direction == kSouth) - (direction == kNorth);
  const int c = col + (direction == kEast) - (direction == kWest);
  if (r < 0 || c < 0 || r >= ObserverEffects::kPipeRows || c >= ObserverEffects::kPipeCols) return -1;
  return r * ObserverEffects::kPipeCols + c;
}

bool is_terminal(int index, uint8_t direction) {
  return (index == kSource && direction == kWest) || (index == kSink && direction == kEast);
}

void monitor(engine::Canvas& canvas, int x, int y) {
  engine::draw_image(canvas, gen::img::images_observer_monitor, x, y);
  canvas.fill_rect(x + 5, y + 5, 22, 21, kScreen);
  for (int row = 0; row < 5; ++row) canvas.fill_rect(x + 5, y + 6 + row * 4, 22, 1, 0x10A4);
}

void static_monitor(engine::Canvas& canvas, int x, uint32_t tick, int seed) {
  monitor(canvas, x, kWallMonitorY);
  const int phase = static_cast<int>((tick / 8) % 8);
  // Pochi frammenti deboli: il rumore non deve far lampeggiare lo schermo.
  for (int i = 0; i < 5; ++i) {
    const int sx = x + 6 + (seed * 3 + i * 7 + phase * 3) % 14;
    const int sy = kWallMonitorY + 7 + (seed + i * 5 + phase) % 16;
    canvas.fill_rect(sx, sy, 5, 1, i & 1 ? kEdge : kSignal);
  }
}

void pirate_monitor(engine::Canvas& canvas, uint32_t tick) {
  constexpr int y = kWallMonitorY;
  monitor(canvas, 352, y);
  canvas.fill_rect(357, y + 5, 22, 21, 0x0000);
  // Sagoma originale: tricorno, viso vuoto, cappotto. Nessun lineamento, per scelta.
  constexpr uint16_t kHat = 0x8C51, kFace = 0xD69A, kCoat = 0x9124;
  canvas.fill_rect(362, y + 7, 12, 3, kHat);
  canvas.fill_rect(359, y + 10, 18, 2, kHat);
  canvas.fill_rect(358, y + 9, 2, 2, kHat);
  canvas.fill_rect(376, y + 9, 2, 2, kHat);
  canvas.fill_rect(364, y + 12, 8, 7, kFace);
  canvas.fill_rect(365, y + 19, 6, 1, kFace);
  canvas.fill_rect(361, y + 21, 14, 5, kCoat);
  canvas.fill_rect(366, y + 21, 4, 2, kFace);
  // Parla per simboli: un segno che compare e sparisce accanto al viso.
  if ((tick / 24) % 2 == 0) {
    canvas.fill_rect(374, y + 14, 1, 1, kMana);
    canvas.fill_rect(376, y + 14, 1, 1, kMana);
    canvas.fill_rect(374, y + 15, 3, 1, kMana);
    canvas.fill_rect(375, y + 16, 1, 1, kMana);
  }
}

void rack_plate(engine::Canvas& canvas, int x, int y, const char* name, uint16_t tag, bool humming) {
  canvas.fill_rect(x + 1, y + 1, 30, 9, 0x0841);
  const int ink = engine::Font::text_width(name) - 1;
  // FARORE richiede meno spazio tra le lettere, mantenendo interi tutti i glifi.
  int tighten = ink > 30 ? ink - 30 : 0;
  int pen = x + 1 + (30 - ink + tighten) / 2;
  for (const char* c = name; *c; ++c) {
    const uint32_t cp = static_cast<uint8_t>(*c);  // nomi in ASCII: un byte è un carattere
    engine::Font::draw_glyph(canvas, pen, y - 1, cp, humming ? kMana : kEdge);
    pen += engine::Font::advance(cp);
    if (tighten > 0 && c[1]) {
      --pen;
      --tighten;
    }
  }
  // Il bollino della dea: lo stesso colore che si ritrova sulle piastrelle.
  canvas.fill_rect(x + 2, y + 12, 28, 3, 0x0841);
  canvas.fill_rect(x + 3, y + 13, 26, 1, tag);
}

// Un foglio plastificato attaccato col nastro tra i monitor e lo schermo grande.
void polinetwork_plaque(engine::Canvas& canvas) {
  constexpr int x = 132, y = 20;
  constexpr uint16_t kPoliBlue = 0x12D6, kPoliLight = 0x54BC, kPoliDark = 0x09CF;
  constexpr uint16_t kSheet = 0xC618, kTape = 0x9C90;
  canvas.fill_rect(x + 1, y + 32, 24, 1, 0x0841);
  canvas.fill_rect(x + 24, y + 1, 1, 32, 0x0841);
  canvas.fill_rect(x, y, 24, 32, kEdge);
  // Il logo è blu: su fondo blu resterebbe solo il bordo, quindi sta sul foglio chiaro.
  canvas.fill_rect(x + 1, y + 1, 22, 19, kSheet);
  engine::draw_image(canvas, gen::img::images_polinetwork_logo_16, x + 4, y + 3);
  canvas.fill_rect(x + 1, y + 20, 22, 11, kPoliBlue);
  canvas.fill_rect(x + 1, y + 20, 22, 1, kPoliLight);
  canvas.fill_rect(x + 1, y + 30, 22, 1, kPoliDark);
  engine::Font::draw_centered(canvas, x, 24, y + 21, "IT", kShine);
  canvas.fill_rect(x - 2, y - 1, 6, 3, kTape);
  canvas.fill_rect(x + 20, y - 1, 6, 3, kTape);
}

void cable(engine::Canvas& canvas, int x, int y, int length, uint16_t color) {
  canvas.fill_rect(x - 1, y, 4, length, 0x0842);
  canvas.fill_rect(x, y, 1, length, color);
  for (int yy = y + 8; yy < y + length; yy += 20) canvas.fill_rect(x - 2, yy, 6, 2, kCase);
}

}  // namespace

void ObserverEffects::reset(bool solved) {
  ticks_ = 0;
  solved_ = solved;
  pipes_known_ = false;
  flow_ticks_ = kFlowTicks;
}

void ObserverEffects::set_pipes(const engine::GameState& state) {
  for (int i = 0; i < kPipeCount; ++i) {
    const bool turns_freely = kPipeStart[i] && i != kLocked;
    pipes_[i] = rotate(kPipeStart[i], turns_freely ? state.counter(kPipeCounter[i]) : 0);
    lit_[i] = false;
    depth_[i] = 0;
  }
  // Il mana entra in ogni piastrella verso cui una bagnata apre; se lei non risponde, perde.
  int queue[kPipeCount];
  int head = 0, tail = 0;
  bool sealed = (pipes_[kSource] & kWest) != 0;
  if (sealed) {
    lit_[kSource] = true;
    queue[tail++] = kSource;
  }
  while (head < tail && sealed) {
    const int at = queue[head++];
    for (uint8_t d = kNorth; d <= kWest; d <<= 1) {
      if (!(pipes_[at] & d) || is_terminal(at, d)) continue;
      const int next = neighbour(at, d);
      if (next < 0 || !(pipes_[next] & opposite(d))) {
        sealed = false;
        break;
      }
      if (lit_[next]) continue;
      lit_[next] = true;
      depth_[next] = static_cast<uint8_t>(depth_[at] + 1);
      queue[tail++] = next;
    }
  }
  sealed = sealed && lit_[kSink] && (pipes_[kSink] & kEast) && !lit_[kRed] && tail <= kReach;
  // Rientrando in una stanza già risolta il mana è già arrivato: si anima solo il momento giusto.
  if (pipes_known_ && sealed && !flowing_) flow_ticks_ = 0;
  flowing_ = sealed;
  pipes_known_ = true;
}

bool ObserverEffects::nayru_led_on() const {
  const int phase = static_cast<int>(ticks_ % (kReach * kBlinkTicks * 2 + kPauseTicks));
  return phase < kReach * kBlinkTicks * 2 && (phase / kBlinkTicks) % 2 == 0;
}

void ObserverEffects::update() {
  ++ticks_;
  if (flow_ticks_ < kFlowTicks) ++flow_ticks_;
}

void ObserverEffects::reveal() { solved_ = true; }

int ObserverEffects::aperture() const {
  constexpr int open = 24;
  const int blink = static_cast<int>(ticks_ % 180) - 150;
  if (blink >= 0 && blink < 8) {
    const int distance = blink < 4 ? 3 - blink : blink - 4;
    return open * distance / 3;
  }
  return open;
}

void ObserverEffects::draw_eye(engine::Canvas& canvas) const {
  if (!canvas.touches(16, 56)) return;
  const int phase = static_cast<int>(ticks_ % (2 * kTintTicks));
  const int step = phase < kTintTicks ? phase : 2 * kTintTicks - phase;
  const auto tint = [&](uint16_t EyePalette::*c) { return engine::mix565(kOrangeEye.*c, kPurpleEye.*c, step, kTintTicks); };
  const uint16_t sclera = tint(&EyePalette::sclera), rim = tint(&EyePalette::rim);
  const uint16_t edge = tint(&EyePalette::edge), shade = tint(&EyePalette::shade);
  const uint16_t stripe = tint(&EyePalette::stripe), scanline = tint(&EyePalette::scanline);
  const int open = aperture();
  constexpr int kHalfWidth = 52;
  constexpr int kLook[] = {0, 1, 0, -1};
  const int look = kLook[(ticks_ / 80) % 4] * 2;
  if (open <= 0) {
    for (int x = -kHalfWidth; x <= kHalfWidth; x += 2) {
      const int y = 46 + (kHalfWidth * kHalfWidth - x * x) * 4 / (kHalfWidth * kHalfWidth);
      canvas.fill_rect(240 + x, y, 2, 2, rim);
    }
    return;
  }
  // La mandorla arriva a punta; l'iride resta circolare anche quando la palpebra scende.
  for (int x = -kHalfWidth; x <= kHalfWidth; x += 2) {
    const int half = open * (kHalfWidth * kHalfWidth - x * x) / (kHalfWidth * kHalfWidth);
    canvas.fill_rect(240 + x, 44 - half - 2, 2, 2, edge);
    canvas.fill_rect(240 + x, 44 + half, 2, 2, rim);
    for (int y = -half; y < half; y += 2) {
      if (!canvas.touches(44 + y, 2)) continue;
      const int ix = x - look;
      const int radius = ix * ix + y * y;
      uint16_t color = y < -half + 4 ? shade : sclera;
      if (radius <= 19 * 19) {
        color = radius > 16 * 16 ? edge : rim;
        if (radius < 15 * 15 && ((ix + y + 48) % 8 < 2)) color = stripe;
        // La stessa pupilla del gatto: squadrata, un riflesso grande in alto e uno piccolo in basso.
        const bool pupil = ix >= -8 && ix < 8 && y >= -12 && y < 12;
        const bool corner = (ix == -8 || ix == 6) && (y == -12 || y == 10);
        if (pupil && !corner) {
          color = kScreen;
          if (ix >= 2 && y >= -10 && y < -6) color = kShine;
          if (ix == -8 && y >= 6 && y < 8) color = kShine;
        }
      }
      if ((44 + y) % 4 == 0 && color == sclera) color = scanline;
      canvas.fill_rect(240 + x, 44 + y, 2, 2, color);
    }
  }
}

void ObserverEffects::draw_pipes(engine::Canvas& canvas) const {
  // Il fronte del mana avanza di una piastrella ogni kStepTicks, poi sale verso l'occhio.
  const int front = flowing_ ? flow_ticks_ / kStepTicks : -1;
  for (int i = 0; i < kPipeCount; ++i) {
    const int x = kPipeX + (i % kPipeCols) * 32, y = kPipeY + (i / kPipeCols) * 32;
    if (!canvas.touches(y, 32)) continue;
    canvas.fill_rect(x + 1, y + 1, 30, 30, kPlate);
    canvas.draw_rect(x + 1, y + 1, 30, 30, kCase);
    if (!kPipeStart[i]) {
      // La piastrella bruciata: crepe, niente canale.
      for (int k = 0; k < 10; ++k) {
        canvas.fill_rect(x + 8 + k * 2, y + 7 + k * 2, 2, 2, 0x0841);
        canvas.fill_rect(x + 24 - k * 2, y + 8 + k * 2, 1, 1, 0x0841);
      }
      continue;
    }
    // I bollini stanno sulla piastrella, non sul canale: non girano con lei.
    if (i == kRed || i == kLocked) {
      canvas.fill_rect(x + 3, y + 3, 7, 7, 0x0841);
      canvas.fill_rect(x + 4, y + 4, 5, 5, i == kRed ? kDin : kMana);
    }
    if (i == kLocked) {
      for (const int bx : {x + 25, x + 4}) {
        for (const int by : {y + 4, y + 25}) {
          if (bx == x + 4 && by == y + 4) continue;
          canvas.fill_rect(bx, by, 3, 3, kEdge);
          canvas.fill_rect(bx + 1, by + 1, 1, 1, kCase);
        }
      }
    }
    const uint8_t open = pipes_[i];
    const bool wet = flowing_ && lit_[i] && depth_[i] <= front;
    const uint16_t core = wet ? kMana : kDry;
    const bool stub = open == kNorth || open == kEast || open == kSouth || open == kWest;
    for (uint8_t d = kNorth; d <= kWest; d <<= 1) {
      if (!(open & d)) continue;
      const bool vertical = d == kNorth || d == kSouth;
      const int ax = vertical ? x + 12 : (d == kEast ? x + 16 : x);
      const int ay = vertical ? (d == kSouth ? y + 16 : y) : y + 12;
      canvas.fill_rect(ax, ay, vertical ? 8 : 16, vertical ? 16 : 8, kChannel);
      canvas.fill_rect(ax + (vertical ? 2 : 0), ay + (vertical ? 0 : 2), vertical ? 4 : 16, vertical ? 16 : 4, core);
    }
    const int hub = stub ? 7 : 5;
    canvas.fill_rect(x + 16 - hub, y + 16 - hub, hub * 2, hub * 2, kChannel);
    canvas.fill_rect(x + 18 - hub, y + 18 - hub, hub * 2 - 4, hub * 2 - 4, core);
    if (stub) canvas.fill_rect(x + 14, y + 14, 4, 4, wet ? kShine : kChannel);
    if (wet) canvas.fill_rect(x + 15, y + 15, 2, 2, kShine);
  }
  // NAYRU spinge sempre il mana fino al bordo; oltre, niente spie finché la rete non è giusta.
  if (canvas.touches(236, 8)) {
    canvas.fill_rect(26, 236, 8, 8, kChannel);
    canvas.fill_rect(26, 238, 8, 4, kMana);
  }
  if (canvas.touches(84, 64)) {
    const int climb = flow_ticks_ - 6 * kStepTicks;
    const int filled = powered() ? (flowing_ ? (climb > 0 ? climb * 4 : 0) : 64) : 0;
    canvas.fill_rect(158, 140, 8, 8, kChannel);
    canvas.fill_rect(158, 142, 6, 4, filled > 0 ? kMana : kDry);
    canvas.fill_rect(161, 84, 4, 62, kChannel);
    canvas.fill_rect(162, 84, 2, 62, kDry);
    const int top = 146 - (filled > 62 ? 62 : filled);
    canvas.fill_rect(162, top, 2, 146 - top, kMana);
    if (filled >= 62) canvas.fill_rect(164, 134, 12, 2, kManaDeep);
  }
}

void ObserverEffects::draw_background(engine::Canvas& canvas) const {
  constexpr uint16_t kFloor = 0x10A3;
  constexpr uint16_t kSeam = 0x0862;
  constexpr uint16_t kWall = 0x18C5;
  canvas.fill_rect(0, 0, engine::Canvas::kWidth, engine::Canvas::kHeight, kFloor);
  canvas.fill_triangle(176, 128, 304, 128, 328, 200, 0x10C3);
  canvas.fill_triangle(176, 128, 328, 200, 152, 200, 0x10C3);
  for (int y = 64; y < 288; y += 32) {
    if (!canvas.touches(y, 32)) continue;
    canvas.fill_rect(32, y, 416, 1, kSeam);
    for (int x = 32; x < 448; x += 32) {
      canvas.fill_rect(x, y, 1, 32, kSeam);
      canvas.fill_rect(x + 5, y + 5, 2, 1, 0x18C4);
      canvas.fill_rect(x + 26, y + 26, 2, 1, 0x18C4);
    }
  }
  canvas.fill_rect(0, 0, 480, 64, kWall);
  canvas.fill_rect(0, 0, 480, 4, 0x0842);
  canvas.fill_rect(32, 61, 352, 3, kCase);
  canvas.fill_rect(416, 61, 32, 3, kCase);
  canvas.fill_rect(0, 64, 32, 64, 0x1083);
  canvas.fill_rect(0, 192, 32, 128, 0x1083);
  canvas.fill_rect(448, 64, 32, 256, 0x1083);
  canvas.fill_rect(0, 288, 480, 32, 0x1083);
  canvas.fill_rect(32, 288, 416, 3, kCase);
  canvas.fill_rect(28, 64, 3, 64, kCase);
  canvas.fill_rect(28, 192, 3, 96, kCase);
  canvas.fill_rect(449, 64, 3, 224, kCase);
  canvas.fill_rect(32, 5, 352, 2, kEdge);
  canvas.fill_rect(416, 5, 32, 2, kEdge);

  // Il varco a nord e i rettangoli d'interazione conservano le coordinate della mappa.
  canvas.fill_rect(384, 0, 32, 64, kFloor);
  canvas.fill_rect(382, 0, 2, 30, kEdge);
  canvas.fill_rect(416, 0, 2, 30, kEdge);
  canvas.fill_rect(387, 3, 26, 2, kSignal);
  canvas.fill_rect(390, 20, 20, 1, kSeam);
  canvas.fill_rect(390, 40, 20, 1, kSeam);

  if (canvas.touches(6, 78)) {
    canvas.fill_rect(160, 6, 160, 78, 0x0842);
    canvas.draw_rect(160, 6, 160, 78, kEdge);
    canvas.draw_rect(162, 9, 156, 72, kCase);
    canvas.fill_rect(164, 12, 152, 62, 0x0000);
    for (int y = 16; y < 74; y += 4) canvas.fill_rect(166, y, 148, 1, 0x0841);
    draw_eye(canvas);
    canvas.fill_rect(164, 77, 104, 1, kPurple);
    canvas.fill_rect(304, 77, 4, 2, kSignal);
    for (int x = 272; x < 298; x += 4) canvas.fill_rect(x, 77, 2, 3, 0x0842);
    static_monitor(canvas, 32, ticks_, 1);
    static_monitor(canvas, 64, ticks_, 2);
    static_monitor(canvas, 96, ticks_, 3);
    pirate_monitor(canvas, ticks_);
  }

  canvas.fill_rect(164, 134, 12, 2, kCase);
  draw_pipes(canvas);

  if (canvas.touches(64, 128)) {
    cable(canvas, 8, 64, 116, kPurple);
    cable(canvas, 15, 72, 116, 0x31A7);
    cable(canvas, 23, 64, 108, kEdge);
    canvas.fill_rect(8, 178, 18, 2, kPurple);
    canvas.fill_rect(15, 186, 14, 2, 0x31A7);
    canvas.fill_rect(23, 170, 9, 2, kEdge);
    canvas.fill_rect(4, 146, 24, 12, 0x9C90);
    canvas.fill_rect(7, 149, 15, 1, kCase);
    canvas.fill_rect(7, 153, 11, 1, kCase);
    cable(canvas, 454, 112, 42, 0x31A7);
  }
  if (canvas.touches(152, 48)) {
    canvas.fill_rect(448, 152, 32, 48, kCase);
    engine::draw_image(canvas, gen::img::images_observer_monitor, 448, 156);
    canvas.fill_rect(453, 161, 22, 21, 0x0000);
    if (solved_) {
      for (int i = 0; i < 3; ++i) canvas.fill_rect(455, 165 + i * 5, 16 - i * 3, 2, kSignal);
    }
    canvas.fill_rect(452, 195, 23, 2, kEdge);
    for (int x = 454; x < 474; x += 4) canvas.fill_rect(x, 195, 1, 2, 0x0842);
  }
  engine::draw_image(canvas, gen::img::images_observer_rack, 0, 32);
  engine::draw_image(canvas, gen::img::images_observer_rack, 448, 32);
  engine::draw_image(canvas, gen::img::images_observer_rack, 0, 208);
  rack_plate(canvas, 0, 32, "DIN", kDin, false);
  rack_plate(canvas, 448, 32, "FARORE", kFarore, false);
  polinetwork_plaque(canvas);
  rack_plate(canvas, 0, 208, "NAYRU", kMana, true);
  // Solo NAYRU ha il led vivo: lampeggia kReach volte, poi una pausa lunga, così si contano.
  if (canvas.touches(232, 6)) {
    canvas.fill_rect(23, 232, 6, 6, 0x0841);
    canvas.fill_rect(24, 233, 4, 4, nayru_led_on() ? kShine : 0x18C3);
  }
  canvas.fill_rect(32, 280, 96, 2, 0x0842);
  canvas.fill_rect(32, 283, 96, 1, kPurple);
  engine::draw_image(canvas, gen::img::images_observer_apples, 64, 256);
}

void ObserverEffects::draw_objects(engine::Canvas& canvas, int min_y, int max_y) const {
  if (148 >= min_y && 148 < max_y) {
    engine::draw_image(canvas, gen::img::images_observer_desk, 176, 116);
    if (canvas.touches(90, 38)) {
      // Il registro: una riga di testo e il soggetto annerito, un quadratino per lettera.
      constexpr int kBars[] = {5, 5, 0};
      for (int i = 0; i < 3; ++i) {
        const int x = 184 + i * 36;
        monitor(canvas, x, 90);
        if (!powered()) {
          // Senza mana i monitor sono spenti: resta solo il led di standby.
          canvas.fill_rect(x + 5, 95, 22, 21, 0x0000);
          canvas.fill_rect(x + 24, 113, 2, 1, 0x8000);
          continue;
        }
        const char digit[] = {static_cast<char>('1' + i), '\0'};
        engine::Font::draw_text(canvas, x + 6, 96, digit, kEdge);
        canvas.fill_rect(x + 13, 99, 12, 1, kEdge);
        if (i == 2 && solved_) {
          canvas.fill_rect(x + 6, 107, 19, 3, kPurple);
          continue;
        }
        for (int k = 0; k < kBars[i]; ++k) canvas.fill_rect(x + 7 + k * 4, 106, 3, 6, kSignal);
        if (kBars[i] == 0) {
          // Parentesi vuote: il soggetto non ha nemmeno una lettera.
          for (const int bx : {x + 9, x + 18}) canvas.fill_rect(bx, 105, 1, 8, kSignal);
          canvas.fill_rect(x + 9, 105, 2, 1, kSignal);
          canvas.fill_rect(x + 9, 112, 2, 1, kSignal);
          canvas.fill_rect(x + 17, 105, 2, 1, kSignal);
          canvas.fill_rect(x + 17, 112, 2, 1, kSignal);
        }
      }
    }
  }
  if (196 >= min_y && 196 < max_y) {
    engine::draw_image(canvas, gen::img::images_observer_chair, 216, 148);
  }
}

}  // namespace game
