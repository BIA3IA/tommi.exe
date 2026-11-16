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

void arrow(Canvas& canvas, int x, int tip_y, bool up) {
  for (int r = 0; r < kArrowRows; ++r) {
    const int y = up ? tip_y + r : tip_y - r;
    canvas.fill_rect(x - r, y, 2 * r + 1, 1, TFT_WHITE);
  }
}

}  // namespace

void ChoiceMenu::open(const char* const* texts, int count, bool on_top, DialogBox::Frame frame,
                      const DialogBox::FrameStyle* style) {
  frame_ = frame;
  style_ = style;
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
  int x = 0, y = 0;
  if (input.clicked(x, y)) {
    const int top = DialogBox::box_y(on_top_);
    if (x >= DialogBox::kX && x < DialogBox::kX + DialogBox::kWidth && y >= top && y < top + DialogBox::kHeight) {
      if (!horizontal_ && count_ > kVisible && x >= kArrowX - 20) {
        if (y < top + DialogBox::kHeight / 2 && first_ > 0) --first_;
        else if (y >= top + DialogBox::kHeight / 2 && first_ + kVisible < count_) ++first_;
        selected_ = first_;
        return;
      }
      const int line = Font::line_height() * kScale;
      const int rows = count_ < kVisible ? count_ : kVisible;
      const int start = top + 8 + (kVisible - rows) * (line + 2) / 2;
      const int row = (y - start) / (line + 2);
      if (horizontal_) selected_ = x >= DialogBox::kX + DialogBox::kWidth / 2 ? 1 : 0;
      else if (y < start || row >= rows) return;
      else selected_ = first_ + row;
      open_ = false;
      return;
    }
  }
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

  const int line = Font::line_height() * kScale;
  const int heart_w = (Font::advance(kHeart) + 3) * kScale;
  const int rows = count_ < kVisible ? count_ : kVisible;
  const int last = horizontal_ ? count_ : first_ + rows;

  int arrow_x = kArrowX;
  int arrow_up = y + kBorder + 8;
  int arrow_down = y + h - kBorder - 9;
  if (!style_ && frame_ == DialogBox::Frame::Plain) {
    DialogBox::draw_frame(canvas, y);
  } else {
    const DialogBox::FrameStyle style = style_ ? *style_ : DialogBox::frame_style(frame_);
    uint8_t motifs = DialogBox::kAllMotifs;
    // Con quattro righe la prima e l'ultima passano sotto i motivi di sinistra e del centro:
    // resta solo quello a destra, e solo se nessuna etichetta ci arriva.
    if (!horizontal_ && rows == kVisible) {
      int widest = 0;
      for (int i = first_; i < last; ++i) {
        const int w = Font::text_width(texts_[i]) * kScale;
        if (w > widest) widest = w;
      }
      const int right = DialogBox::motif_x(style, DialogBox::kMotifRight);
      motifs = x + kTextX + widest + 8 <= right ? DialogBox::kMotifRight : 0;
      if (motifs) {
        // Le frecce scendono sotto il motivo, dove le righe non arrivano.
        const int motif_h = style.height * style.scale;
        arrow_x = right + style.width * style.scale / 2;
        arrow_up = y + motif_h + 3;
        arrow_down = y + h - motif_h - 4;
      }
    }
    DialogBox::draw_frame(canvas, y, style, motifs);
  }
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
  if (first_ > 0) arrow(canvas, arrow_x, arrow_up, true);
  if (last < count_) arrow(canvas, arrow_x, arrow_down, false);
}

}  // namespace engine
