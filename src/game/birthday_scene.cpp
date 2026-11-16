#include "birthday_scene.h"

#include "../engine/font.h"

namespace game {

namespace {

using engine::Canvas;
using engine::Font;

constexpr uint32_t kUnlockTicks = 60;  // la riga del companion compare dopo due secondi
constexpr uint16_t kPink = 0xFB56;

}  // namespace

void BirthdayScene::open(engine::Scene* back) {
  back_ = back;
  finished_ = false;
  scenes_.change(this);
}

void BirthdayScene::update(const engine::Input& input) {
  ++ticks_;
  if (finished_ || ticks_ < kUnlockTicks) return;
  int x = 0, y = 0;
  if (input.pressed(platform::BTN_A) || input.clicked(x, y)) {
    finished_ = true;
    scenes_.change(back_, 24);
  }
}

void BirthdayScene::draw(Canvas& c) {
  c.fill(TFT_BLACK);
  static const char kWish[] = "BUON COMPLEANNO, TOMMI ";
  static const char kHeart[] = "\xE2\x99\xA1";
  const int x = (Canvas::kWidth - (Font::text_width(kWish) + Font::text_width(kHeart)) * 3) / 2;
  Font::draw_text(c, x, 120, kWish, TFT_WHITE, 3);
  Font::draw_text(c, x + Font::text_width(kWish) * 3, 120, kHeart, kPink, 3);
  if (ticks_ >= kUnlockTicks && (ticks_ / 20) % 3 != 0) {
    Font::draw_centered(c, 0, Canvas::kWidth, 232, "MODALIT\xC3\x80 COMPANION SBLOCCATA", 0xFFE0, 2);
  }
}

}  // namespace game
