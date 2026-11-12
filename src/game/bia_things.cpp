#include "bia_things.h"

#include <cstring>

namespace game {
namespace {

constexpr uint16_t kInk = 0x18C3;
constexpr uint16_t kMetal = 0xBDF7;
constexpr uint16_t kLight = 0xEF7D;
constexpr uint16_t kPurple = 0x9297;
constexpr uint16_t kLilac = 0xB31C;
constexpr uint16_t kBlue = 0x34B7;
constexpr uint16_t kGold = 0xDDAE;
constexpr uint16_t kBlack = 0x2104;
constexpr uint16_t kBoard = 0x10E9;
constexpr uint16_t kSmoke = 0x6B4D;

// Molletta da capelli con un personaggino dalle orecchie a punta sopra.
void clip(engine::Canvas& canvas) {
  if (!canvas.touches(254, 12)) return;
  canvas.fill_rect(158, 265, 17, 1, kInk);
  for (int i = 0; i < 8; ++i) canvas.fill_rect(159 + 2 * i, 261, 1, 4, kPurple);
  canvas.fill_rect(158, 259, 17, 2, kPurple);
  canvas.fill_rect(160, 259, 13, 1, kLilac);
  canvas.fill_rect(163, 255, 7, 4, kLight);
  canvas.fill_rect(163, 254, 1, 1, kLight);
  canvas.fill_rect(169, 254, 1, 1, kLight);
  canvas.fill_rect(165, 256, 1, 1, kInk);
  canvas.fill_rect(167, 256, 1, 1, kInk);
}

// Le chiavi di Nyx: anello, chiave, telecomando nero e la targhetta viola.
void keys(engine::Canvas& canvas) {
  if (!canvas.touches(226, 15)) return;
  canvas.fill_rect(106, 240, 17, 1, kInk);
  canvas.draw_rect(107, 228, 7, 7, kMetal);
  canvas.fill_rect(108, 235, 2, 5, kMetal);
  canvas.fill_rect(110, 237, 1, 1, kMetal);
  canvas.fill_rect(110, 239, 1, 1, kMetal);
  canvas.fill_rect(113, 231, 9, 6, kBlack);
  canvas.fill_rect(115, 232, 2, 1, kMetal);
  canvas.fill_rect(118, 232, 2, 1, kMetal);
  canvas.fill_rect(117, 234, 1, 1, kMetal);
  canvas.fill_rect(112, 226, 6, 4, kPurple);
  canvas.fill_rect(113, 227, 4, 1, kLight);
}

// ESP32 con la schermatura e i piedini dorati, e il saldatore spento lì accanto.
void esp32(engine::Canvas& canvas) {
  if (!canvas.touches(176, 18)) return;
  canvas.fill_rect(37, 193, 22, 1, kInk);
  canvas.fill_rect(38, 180, 11, 13, kBoard);
  canvas.fill_rect(39, 181, 9, 6, kMetal);
  canvas.fill_rect(40, 188, 6, 1, kGold);
  for (int i = 0; i < 5; ++i) {
    canvas.fill_rect(37, 182 + 2 * i, 1, 1, kGold);
    canvas.fill_rect(49, 182 + 2 * i, 1, 1, kGold);
  }
  canvas.fill_rect(53, 176, 1, 2, kInk);
  canvas.fill_rect(52, 178, 3, 9, kPurple);
  canvas.fill_rect(52, 178, 1, 9, kLilac);
  canvas.fill_rect(53, 187, 1, 4, kMetal);
  canvas.fill_rect(53, 191, 1, 2, kInk);
}

// Uno switch MX sfuso: corpo nero, coperchio fumé, stelo blu a croce.
void key_switch(engine::Canvas& canvas) {
  if (!canvas.touches(217, 14)) return;
  canvas.fill_rect(305, 229, 13, 1, kInk);
  canvas.fill_rect(306, 222, 11, 7, kBlack);
  canvas.fill_rect(307, 219, 9, 5, kSmoke);
  canvas.fill_rect(310, 217, 3, 6, kBlue);
  canvas.fill_rect(309, 219, 5, 2, kBlue);
  canvas.fill_rect(308, 229, 1, 2, kGold);
  canvas.fill_rect(314, 229, 1, 2, kGold);
}

}  // namespace

void draw_bia_things(engine::Canvas& canvas, const char* room, const engine::GameState& state) {
  if (!room) return;
  using gen::story::Flag;
  if (std::strcmp(room, "LIBRARY") == 0 && !state.flag(Flag::F_bia_clip_found)) clip(canvas);
  if (std::strcmp(room, "STATION") == 0 && !state.flag(Flag::F_bia_keys_found)) keys(canvas);
  if (std::strcmp(room, "AULA") == 0 && !state.flag(Flag::F_bia_esp32_found)) esp32(canvas);
  if (std::strcmp(room, "OBSERVER") == 0 && !state.flag(Flag::F_bia_switch_found)) key_switch(canvas);
}

}  // namespace game
