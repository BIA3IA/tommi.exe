#include "choice_menu.h"

#include "dialog_box.h"
#include "font.h"

namespace engine {

namespace {

constexpr int kScale = DialogBox::kTextScale;
constexpr int kBorder = 4;
constexpr int kHeart = 0x2661;  // ♡
constexpr uint16_t kHeartColor = 0xF800;
constexpr int kTextX = 48;
constexpr int kColumnWidth = DialogBox::kWidth / 2 - kTextX - kBorder;

}  // namespace

void ChoiceMenu::open(const char* const* texts, int count, bool on_top) {
  count_ = count < kMaxOptions ? count : kMaxOptions;
  for (int i = 0; i < count_; ++i) texts_[i] = texts[i];
  selected_ = 0;
  on_top_ = on_top;
  open_ = count_ > 0;
  // Un'etichetta tagliata dal bordo non si legge: meglio impilarle.
  horizontal_ = count_ == 2;
  for (int i = 0; i < count_ && horizontal_; ++i) horizontal_ = Font::text_width(texts_[i]) * kScale <= kColumnWidth;
}

void ChoiceMenu::update(const Input& input) {
  if (!open_) return;
  const auto back = horizontal_ ? platform::BTN_LEFT : platform::BTN_UP;
  const auto next = horizontal_ ? platform::BTN_RIGHT : platform::BTN_DOWN;
  if (input.pressed(back) && selected_ > 0) --selected_;
  if (input.pressed(next) && selected_ < count_ - 1) ++selected_;
  if (input.pressed(platform::BTN_A)) open_ = false;
}

void ChoiceMenu::draw(Canvas& canvas) const {
  if (!open_) return;
  const int x = DialogBox::kX;
  const int y = on_top_ ? DialogBox::kTopY : DialogBox::kBottomY;
  const int w = DialogBox::kWidth;
  const int h = DialogBox::kHeight;
  if (!canvas.touches(y, h)) return;

  canvas.fill_rect(x, y, w, h, TFT_WHITE);
  canvas.fill_rect(x + kBorder, y + kBorder, w - 2 * kBorder, h - 2 * kBorder, TFT_BLACK);

  const int line = Font::line_height() * kScale;
  const int heart_w = (Font::advance(kHeart) + 3) * kScale;
  for (int i = 0; i < count_; ++i) {
    int tx;
    int ty;
    if (horizontal_) {
      tx = x + kTextX + i * (w / 2);
      ty = y + (h - line) / 2;
    } else {
      // Centrate in verticale: con meno opzioni il blocco scende di mezza riga per ognuna in meno.
      tx = x + kTextX;
      ty = y + 8 + ((kMaxOptions - count_) / 2.0f + i) * (line + 2);
    }
    if (i == selected_) Font::draw_glyph(canvas, tx - heart_w, ty, kHeart, kHeartColor, kScale);
    Font::draw_text(canvas, tx, ty, texts_[i], i == selected_ ? 0xFFE0 : TFT_WHITE, kScale);
  }
}

}  // namespace engine
