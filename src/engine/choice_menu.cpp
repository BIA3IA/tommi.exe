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
  bool fit = true;
  for (int i = 0; i < count_ && fit; ++i) fit = Font::text_width(texts_[i]) * kScale <= kColumnWidth;
  if (fit && count_ == 2) layout_ = Layout::Row;
  else if (fit && count_ > kVisible) layout_ = Layout::Columns;
  else layout_ = Layout::List;
}

int ChoiceMenu::rows() const {
  if (layout_ == Layout::Row) return 1;
  if (layout_ == Layout::Columns) return (count_ + 1) / 2;
  return count_ < kVisible ? count_ : kVisible;
}

int ChoiceMenu::row_of(int i) const {
  if (layout_ == Layout::Row) return 0;
  if (layout_ == Layout::Columns) return i % rows();
  return i - first_;
}

int ChoiceMenu::column_of(int i) const {
  if (layout_ == Layout::Row) return i;
  if (layout_ == Layout::Columns) return i / rows();
  return 0;
}

bool ChoiceMenu::touch(int x, int y) {
  if (!open_) return false;
  const int top = DialogBox::box_y(on_top_);
  if (x < DialogBox::kX || x >= DialogBox::kX + DialogBox::kWidth || y < top || y >= top + DialogBox::kHeight)
    return false;
  if (layout_ == Layout::List && count_ > kVisible && x >= kArrowX - 20) {
    if (y < top + DialogBox::kHeight / 2 && first_ > 0) --first_;
    else if (y >= top + DialogBox::kHeight / 2 && first_ + kVisible < count_) ++first_;
    selected_ = first_;
    return true;
  }
  const int n = rows();
  const int line = Font::line_height() * kScale;
  const int start = top + 8 + (kVisible - n) * (line + 2) / 2;
  const int row = (y - start) / (line + 2);
  const int column = x >= DialogBox::kX + DialogBox::kWidth / 2 ? 1 : 0;
  if (layout_ == Layout::Row) selected_ = column;
  else if (y < start || row >= n) return true;
  else if (layout_ == Layout::Columns) {
    if (column * n + row >= count_) return true;
    selected_ = column * n + row;
  } else selected_ = first_ + row;
  open_ = false;
  return true;
}

void ChoiceMenu::update(const Input& input) {
  if (!open_) return;
  const int n = rows();
  int x = 0, y = 0;
  if (input.clicked(x, y) && touch(x, y)) return;
  if (layout_ == Layout::Row) {
    if (input.pressed(platform::BTN_LEFT) && selected_ > 0) --selected_;
    if (input.pressed(platform::BTN_RIGHT) && selected_ < count_ - 1) ++selected_;
  } else if (layout_ == Layout::Columns) {
    // Su e giù seguono l'ordine di lettura: dal fondo della prima colonna si passa in cima alla seconda.
    if (input.pressed(platform::BTN_UP) && selected_ > 0) --selected_;
    else if (input.pressed(platform::BTN_DOWN) && selected_ < count_ - 1) ++selected_;
    else if (input.pressed(platform::BTN_LEFT) && column_of(selected_) == 1) selected_ -= n;
    // Nella colonna destra può mancare l'ultima riga: si va su quella sopra.
    else if (input.pressed(platform::BTN_RIGHT) && column_of(selected_) == 0) {
      selected_ = selected_ + n < count_ ? selected_ + n : count_ - 1;
    }
  } else {
    if (input.pressed(platform::BTN_UP) && selected_ > 0) --selected_;
    if (input.pressed(platform::BTN_DOWN) && selected_ < count_ - 1) ++selected_;
    if (selected_ < first_) first_ = selected_;
    if (selected_ >= first_ + kVisible) first_ = selected_ - kVisible + 1;
  }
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
  const int n = rows();
  const int begin = layout_ == Layout::List ? first_ : 0;
  const int last = layout_ == Layout::List ? first_ + n : count_;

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
    if (layout_ != Layout::Row && n == kVisible) {
      int reach = 0;
      for (int i = begin; i < last; ++i) {
        const int end = (column_of(i) ? kSecondColumnX : kTextX) + Font::text_width(texts_[i]) * kScale;
        if (end > reach) reach = end;
      }
      const int right = DialogBox::motif_x(style, DialogBox::kMotifRight);
      motifs = x + reach + 8 <= right ? DialogBox::kMotifRight : 0;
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
  for (int i = begin; i < last; ++i) {
    const int tx = x + (column_of(i) ? kSecondColumnX : kTextX);
    // Centrate in verticale: con meno righe il blocco scende di mezza riga per ognuna in meno.
    const int ty = layout_ == Layout::Row ? y + (h - line) / 2
                                          : y + 8 + (kVisible - n) * (line + 2) / 2 + row_of(i) * (line + 2);
    if (i == selected_) Font::draw_glyph(canvas, tx - heart_w, ty, kHeart, kHeartColor, kScale);
    Font::draw_text(canvas, tx, ty, texts_[i], i == selected_ ? 0xFFE0 : TFT_WHITE, kScale);
  }
  if (first_ > 0) arrow(canvas, arrow_x, arrow_up, true);
  if (last < count_) arrow(canvas, arrow_x, arrow_down, false);
}

}  // namespace engine
