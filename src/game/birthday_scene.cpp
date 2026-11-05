#include "birthday_scene.h"

#include "../engine/font.h"

namespace game {

namespace {

using engine::Canvas;
using engine::Font;

constexpr uint32_t kUnlockTicks = 60;  // la riga del companion compare dopo due secondi
constexpr uint16_t kPink = 0xFB56;

void draw_centered(Canvas& c, const char* text, int y, uint16_t color, int scale) {
  Font::draw_text(c, (Canvas::kWidth - Font::text_width(text) * scale) / 2, y, text, color, scale);
}

}  // namespace

void BirthdayScene::open(engine::Scene* back) {
  back_ = back;
  finished_ = false;
  scenes_.change(this);
}

void BirthdayScene::update(const engine::Input& input) {
  ++ticks_;
  if (finished_ || ticks_ < kUnlockTicks) return;
  if (input.pressed(platform::BTN_A)) {
    finished_ = true;
    scenes_.change(back_, 24);
  }
}

void BirthdayScene::draw(Canvas& c) {
  c.fill(TFT_BLACK);
  draw_centered(c, "BUON COMPLEANNO, TOMMI.", 96, TFT_WHITE, 3);
  draw_centered(c, "FATTO CON AMORE, BIA \xE2\x99\xA1", 150, kPink, 2);
  if (ticks_ >= kUnlockTicks && (ticks_ / 20) % 3 != 0) {
    draw_centered(c, "MODALIT\xC3\x80 COMPANION SBLOCCATA", 232, 0xFFE0, 2);
  }
}

}  // namespace game
