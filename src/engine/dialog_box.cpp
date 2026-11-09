#include "dialog_box.h"

#include "font.h"
#include "image.h"

namespace engine {

namespace {

constexpr int kPortraitSize = 64;
constexpr int kPadding = 16;
constexpr int kRightPadding = 12;
constexpr int kTextTop = 20;

int text_left(bool portrait) { return portrait ? kPadding + kPortraitSize + kPadding : kPadding; }

}  // namespace

void DialogBox::open(const Line& line) {
  TextLayout::Options options;
  options.max_width = (kWidth - text_left(line.portrait != nullptr) - kRightPadding) / kTextScale;
  options.asterisk = line.asterisk;
  options.cat_name = line.cat_name;
  layout_.layout(line.text, options);

  portrait_ = line.portrait;
  default_speed_ = line.speed > 0 ? line.speed : 1;
  page_ = 0;
  shown_ = 0;
  wait_ = layout_.lead_pause();
  open_ = true;
}

void DialogBox::draw_frame(Canvas& canvas, int y) {
  canvas.fill_rect(kX, y, kWidth, kHeight, TFT_WHITE);
  canvas.fill_rect(kX + kBorder, y + kBorder, kWidth - 2 * kBorder, kHeight - 2 * kBorder, TFT_BLACK);
}

bool DialogBox::page_complete() const {
  return page_ >= layout_.page_count() || shown_ >= layout_.page(page_).size;
}

void DialogBox::reveal_next() {
  const LaidGlyph& g = layout_.page(page_)[shown_++];
  letter_this_tick_ = g.cp;
  wait_ = g.pause_after;
}

void DialogBox::update(const Input& input) {
  ++ticks_;
  letter_this_tick_ = 0;
  if (!open_) return;

  if (page_complete()) {
    if (input.pressed(platform::BTN_A)) {
      if (page_ + 1 < layout_.page_count()) {
        ++page_;
        shown_ = 0;
        wait_ = 0;
      } else {
        open_ = false;
      }
    }
    return;
  }

  if (input.pressed(platform::BTN_B)) {
    shown_ = layout_.page(page_).size;
    wait_ = 0;
    return;
  }

  if (wait_ > 0) {
    --wait_;
    return;
  }

  const int speed = layout_.page(page_)[shown_].speed;
  for (int i = 0, n = speed > 0 ? speed : default_speed_; i < n && !page_complete(); ++i) {
    reveal_next();
    if (wait_ > 0) break;
  }
}

void DialogBox::draw(Canvas& canvas) const {
  if (!open_) return;
  const int y = box_y(on_top_);
  if (!canvas.touches(y, kHeight)) return;
  draw_frame(canvas, y);

  if (portrait_) {
    // I ritratti provvisori sono 32×32, quelli veri 64×64: entrambi occupano lo stesso spazio.
    const int scale = portrait_->width > 0 ? kPortraitSize / portrait_->width : 1;
    draw_image(canvas, *portrait_, kX + kPadding, y + (kHeight - kPortraitSize) / 2, {}, false, scale);
  }

  if (page_ < layout_.page_count()) {
    const int left = kX + text_left(portrait_ != nullptr);
    const int top = y + kTextTop;
    const GlyphSpan page = layout_.page(page_);
    for (int i = 0; i < shown_; ++i) {
      const LaidGlyph& g = page[i];
      int dx = 0;
      int dy = 0;
      if (g.shake) {
        // Cambia ogni 2 tick: a ogni tick sarebbe un ronzio illeggibile.
        const uint32_t h = (static_cast<uint32_t>(i) * 73856093u) ^ ((ticks_ / 2) * 19349663u);
        dx = static_cast<int>(h % 3) - 1;
        dy = static_cast<int>((h / 3) % 3) - 1;
      }
      Font::draw_glyph(canvas, left + (g.x + dx) * kTextScale,
                       top + (g.line * Font::line_height() + dy) * kTextScale, g.cp, TFT_WHITE, kTextScale);
    }
  }

  if (page_complete() && (ticks_ / 8) % 2 == 0) {
    const int ax = kX + kWidth - 28;
    const int ay = y + kHeight - 20;
    canvas.fill_triangle(ax, ay, ax + 12, ay, ax + 6, ay + 6, TFT_WHITE);
  }
}

}  // namespace engine
