#include "bia_things.h"

#include <cstring>

namespace game {
namespace {

constexpr uint16_t kInk = 0x18C3;
constexpr uint16_t kMetal = 0xBDF7;
constexpr uint16_t kLight = 0xEF7D;
constexpr uint16_t kPurple = 0x9297;
constexpr uint16_t kBlue = 0x34B7;

bool found(const engine::GameState& state, gen::story::Flag flag) {
  return state.flags[static_cast<std::size_t>(flag)];
}

void glasses(engine::Canvas& canvas) {
  if (!canvas.touches(256, 10)) return;
  canvas.fill_rect(156, 265, 20, 1, kInk);
  canvas.draw_rect(156, 258, 8, 6, kPurple);
  canvas.draw_rect(167, 258, 8, 6, kPurple);
  canvas.fill_rect(164, 259, 3, 1, kMetal);
  canvas.fill_rect(155, 256, 2, 4, kPurple);
  canvas.fill_rect(174, 256, 3, 2, kPurple);
  canvas.fill_rect(157, 259, 3, 1, kLight);
  canvas.fill_rect(168, 259, 3, 1, kLight);
}

void charger(engine::Canvas& canvas) {
  if (!canvas.touches(227, 15)) return;
  canvas.fill_rect(106, 239, 16, 2, kInk);
  canvas.fill_rect(106, 228, 9, 9, kLight);
  canvas.fill_rect(106, 228, 9, 1, kMetal);
  canvas.fill_rect(108, 227, 1, 2, kMetal);
  canvas.fill_rect(112, 227, 1, 2, kMetal);
  canvas.fill_rect(108, 231, 5, 3, kPurple);
  canvas.fill_rect(115, 233, 5, 1, kMetal);
  canvas.fill_rect(119, 233, 1, 7, kMetal);
  canvas.fill_rect(116, 239, 4, 1, kMetal);
  canvas.fill_rect(115, 238, 2, 3, kLight);
}

void bottle(engine::Canvas& canvas) {
  if (!canvas.touches(176, 17)) return;
  canvas.fill_rect(43, 192, 11, 1, kInk);
  canvas.fill_rect(45, 176, 6, 3, kMetal);
  canvas.fill_rect(44, 179, 8, 12, kBlue);
  canvas.fill_rect(43, 181, 1, 9, kBlue);
  canvas.fill_rect(52, 181, 1, 9, kInk);
  canvas.fill_rect(45, 180, 1, 10, kLight);
  canvas.fill_rect(47, 183, 4, 4, kPurple);
  canvas.fill_rect(48, 184, 2, 1, kLight);
}

void card(engine::Canvas& canvas) {
  if (!canvas.touches(216, 15)) return;
  canvas.fill_rect(304, 230, 17, 1, kInk);
  canvas.draw_rect(308, 216, 10, 7, kPurple);
  canvas.fill_rect(304, 221, 17, 9, kMetal);
  canvas.fill_rect(304, 221, 17, 1, kLight);
  canvas.fill_rect(306, 223, 4, 4, kPurple);
  canvas.fill_rect(312, 224, 6, 1, kInk);
  canvas.fill_rect(312, 226, 4, 1, kInk);
}

}  // namespace

void draw_bia_things(engine::Canvas& canvas, const char* room, const engine::GameState& state) {
  if (!room) return;
  using gen::story::Flag;
  if (std::strcmp(room, "LIBRARY") == 0 && !found(state, Flag::F_bia_glasses_found)) glasses(canvas);
  if (std::strcmp(room, "STATION") == 0 && !found(state, Flag::F_bia_charger_found)) charger(canvas);
  if (std::strcmp(room, "AULA") == 0 && !found(state, Flag::F_bia_bottle_found)) bottle(canvas);
  if (std::strcmp(room, "OBSERVER") == 0 && !found(state, Flag::F_bia_card_found)) card(canvas);
}

}  // namespace game
