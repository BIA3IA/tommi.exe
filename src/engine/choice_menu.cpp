#include "choice_menu.h"

#include "dialog_box.h"
#include "font.h"

namespace engine {

namespace {

constexpr int kScale = DialogBox::kTextScale;
constexpr int kBorder = DialogBox::kBorder;
constexpr int kHeart = 0x2661;  // ♡
constexpr uint16_t kHeartColor = 0xF800;
constexpr int kTextX = 48;
constexpr int kColumnWidth = DialogBox::kWidth / 2 - kTextX - kBorder;
// La colonna destra parte un po' prima della metà: un'etichetta larga quanto la colonna
// non arriva a sfiorare il bordo.
constexpr int kSecondColumnX = DialogBox::kWidth / 2 + kTextX - 16;
constexpr int kArrowX = DialogBox::kX + DialogBox::kWidth - 28;  // centro delle frecce
constexpr int kArrowRows = 6;

void arrow(Canvas& canvas, int tip_y, bool up) {
  for (int r = 0; r < kArrowRows; ++r) {
    const int y = up ? tip_y + r : tip_y - r;
    canvas.fill_rect(kArrowX - r, y, 2 * r + 1, 1, TFT_WHITE);
  }
}

}  // namespace

void ChoiceMenu::open(const char* const* texts, int count, bool on_top) {
  count_ = count < kMaxOptions ? count : kMaxOptions;
  for (int i = 0; i < count_; ++i) texts_[i] = texts[i];
  selected_ = 0;
  first_ = 0;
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
  if (selected_ < first_) first_ = selected_;
  if (selected_ >= first_ + kVisible) first_ = selected_ - kVisible + 1;
  if (input.pressed(platform::BTN_A)) open_ = false;
}

void ChoiceMenu::draw(Canvas& canvas) const {
  if (!open_) return;
  const int x = DialogBox::kX;
  const int y = DialogBox::box_y(on_top_);
  const int h = DialogBox::kHeight;
  if (!canvas.touches(y, h)) return;
  DialogBox::draw_frame(canvas, y);

  const int line = Font::line_height() * kScale;
  const int heart_w = (Font::advance(kHeart) + 3) * kScale;
  const int rows = count_ < kVisible ? count_ : kVisible;
  const int last = horizontal_ ? count_ : first_ + rows;
  for (int i = horizontal_ ? 0 : first_; i < last; ++i) {
    int tx;
    int ty;
    if (horizontal_) {
      tx = x + (i ? kSecondColumnX : kTextX);
      ty = y + (h - line) / 2;
    } else {
      // Centrate in verticale: con meno opzioni il blocco scende di mezza riga per ognuna in meno.
      tx = x + kTextX;
      ty = y + 8 + (kVisible - rows) * (line + 2) / 2 + (i - first_) * (line + 2);
    }
    if (i == selected_) Font::draw_glyph(canvas, tx - heart_w, ty, kHeart, kHeartColor, kScale);
    Font::draw_text(canvas, tx, ty, texts_[i], i == selected_ ? 0xFFE0 : TFT_WHITE, kScale);
  }
  if (first_ > 0) arrow(canvas, y + kBorder + 8, true);
  if (last < count_) arrow(canvas, y + h - kBorder - 9, false);
}

}  // namespace engine
