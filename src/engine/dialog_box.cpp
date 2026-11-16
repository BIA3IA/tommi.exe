#include "dialog_box.h"

#include "color.h"
#include "font.h"
#include "image.h"

namespace engine {

namespace {

constexpr int kPortraitSize = 64;
constexpr int kPadding = 16;
constexpr int kRightPadding = 12;
constexpr int kTextTop = 20;

int text_left(bool portrait) { return portrait ? kPadding + kPortraitSize + kPadding : kPadding; }

void jagged_frame(Canvas& canvas, int x, int y, int w, int h, uint16_t color) {
  for (int i = 0; i < w; i += 8) {
    const int inset = (i / 8) % 2 ? 4 : 0;
    const int length = i + 8 <= w ? 8 : w - i;
    canvas.fill_rect(x + i, y + inset, length, 2, color);
    canvas.fill_rect(x + i, y + h - inset - 2, length, 2, color);
    if (i > 0) {
      canvas.fill_rect(x + i, y, 2, 6, color);
      canvas.fill_rect(x + i, y + h - 6, 2, 6, color);
    }
  }
  for (int i = 0; i < h; i += 8) {
    const int inset = (i / 8) % 2 ? 4 : 0;
    const int length = i + 8 <= h ? 8 : h - i;
    canvas.fill_rect(x + inset, y + i, 2, length, color);
    canvas.fill_rect(x + w - inset - 2, y + i, 2, length, color);
    if (i > 0) {
      canvas.fill_rect(x, y + i, 6, 2, color);
      canvas.fill_rect(x + w - 6, y + i, 6, 2, color);
    }
  }
}

void stepped_frame(Canvas& canvas, int x, int y, int w, int h, uint16_t color) {
  canvas.fill_rect(x + 8, y + 2, w - 16, 2, color);
  canvas.fill_rect(x + 8, y + h - 4, w - 16, 2, color);
  canvas.fill_rect(x + 2, y + 8, 2, h - 16, color);
  canvas.fill_rect(x + w - 4, y + 8, 2, h - 16, color);
  for (int side = 0; side < 2; ++side) {
    const int sx = side ? x + w - 8 : x + 4;
    canvas.fill_rect(sx, y + 4, 4, 2, color);
    canvas.fill_rect(sx, y + h - 6, 4, 2, color);
    canvas.fill_rect(side ? x + w - 6 : x + 4, y + 6, 2, 2, color);
    canvas.fill_rect(side ? x + w - 6 : x + 4, y + h - 8, 2, 2, color);
  }
}

void dashed_frame(Canvas& canvas, int x, int y, int w, int h, uint16_t color) {
  for (int i = 0; i < w; i += 12) {
    const int length = i + 8 <= w ? 8 : w - i;
    canvas.fill_rect(x + i, y + 2, length, 2, color);
    canvas.fill_rect(x + i, y + h - 4, length, 2, color);
  }
  for (int i = 0; i < h; i += 12) {
    const int length = i + 8 <= h ? 8 : h - i;
    canvas.fill_rect(x + 2, y + i, 2, length, color);
    canvas.fill_rect(x + w - 4, y + i, 2, length, color);
  }
  // Gli angoli pieni tengono insieme i trattini, che altrimenti sembrano sparsi.
  for (int side = 0; side < 2; ++side) {
    const int sx = side ? x + w - 8 : x;
    canvas.fill_rect(sx, y + 2, 8, 2, color);
    canvas.fill_rect(sx, y + h - 4, 8, 2, color);
    canvas.fill_rect(side ? x + w - 4 : x + 2, y, 2, 8, color);
    canvas.fill_rect(side ? x + w - 4 : x + 2, y + h - 8, 2, 8, color);
  }
}

void outline(Canvas& canvas, int x, int y, int w, int h, uint16_t color) {
  canvas.fill_rect(x, y, w, 2, color);
  canvas.fill_rect(x, y + h - 2, w, 2, color);
  canvas.fill_rect(x, y, 2, h, color);
  canvas.fill_rect(x + w - 2, y, 2, h, color);
}

void double_frame(Canvas& canvas, int x, int y, int w, int h, uint16_t color, uint16_t inner) {
  outline(canvas, x, y, w, h, color);
  outline(canvas, x + 4, y + 4, w - 8, h - 8, inner);
}

void riveted_frame(Canvas& canvas, int x, int y, int w, int h, uint16_t color, uint16_t rivet) {
  outline(canvas, x + 2, y + 2, w - 4, h - 4, color);
  constexpr int kAcross = 16, kDown = 4;
  for (int i = 0; i <= kAcross; ++i) {
    const int rx = x + 1 + i * (w - 6) / kAcross;
    canvas.fill_rect(rx, y + 1, 4, 4, rivet);
    canvas.fill_rect(rx, y + h - 5, 4, 4, rivet);
  }
  for (int i = 1; i < kDown; ++i) {
    const int ry = y + 1 + i * (h - 6) / kDown;
    canvas.fill_rect(x + 1, ry, 4, 4, rivet);
    canvas.fill_rect(x + w - 5, ry, 4, 4, rivet);
  }
}

void wavy_frame(Canvas& canvas, int x, int y, int w, int h, uint16_t color) {
  constexpr int kWave[] = {0, 1, 2, 3, 4, 3, 2, 1};
  for (int i = 0; i < w; i += 2) {
    const int off = kWave[(i / 2) % 8];
    const int length = i + 2 <= w ? 2 : w - i;
    canvas.fill_rect(x + i, y + off, length, 2, color);
    canvas.fill_rect(x + i, y + h - 2 - off, length, 2, color);
  }
  for (int i = 0; i < h; i += 2) {
    const int off = kWave[(i / 2) % 8];
    const int length = i + 2 <= h ? 2 : h - i;
    canvas.fill_rect(x + off, y + i, 2, length, color);
    canvas.fill_rect(x + w - 2 - off, y + i, 2, length, color);
  }
}

void scroll_frame(Canvas& canvas, int x, int y, int w, int h, uint16_t color, uint16_t curl) {
  canvas.fill_rect(x + 12, y + 2, w - 24, 2, color);
  canvas.fill_rect(x + 12, y + h - 4, w - 24, 2, color);
  canvas.fill_rect(x + 2, y + 12, 2, h - 24, color);
  canvas.fill_rect(x + w - 4, y + 12, 2, h - 24, color);
  // Angoli arrotondati che si arricciano verso l'interno, come i bordi di una pergamena.
  for (int sx = 0; sx < 2; ++sx) {
    for (int sy = 0; sy < 2; ++sy) {
      const auto at = [&](int dx, int dy, int cw, int ch, uint16_t c) {
        canvas.fill_rect(sx ? x + w - dx - cw : x + dx, sy ? y + h - dy - ch : y + dy, cw, ch, c);
      };
      at(8, 2, 4, 2, color);
      at(6, 4, 2, 2, color);
      at(4, 6, 2, 2, color);
      at(2, 8, 2, 4, color);
      at(8, 6, 2, 2, curl);
      at(6, 8, 2, 2, curl);
      at(8, 8, 2, 2, curl);
    }
  }
}

}  // namespace

void DialogBox::open(const Line& line) {
  TextLayout::Options options;
  options.max_width = (kWidth - text_left(line.portrait != nullptr) - kRightPadding) / kTextScale;
  options.asterisk = line.asterisk;
  options.cat_name = line.cat_name;
  layout_.layout(line.text, options);

  portrait_ = line.portrait;
  frame_ = line.frame;
  style_ = line.style;
  opened_at_ = ticks_;
  default_speed_ = line.speed > 0 ? line.speed : 1;
  page_ = 0;
  shown_ = 0;
  wait_ = layout_.lead_pause();
  open_ = true;
}

namespace {

// La stessa impronta della scocca: quattro ovali inclinati e cuscinetto a tre lobi.
constexpr const char* kPaw[] = {
    ".....#.....#.....", "....###...###....", "....####.####....", "....####.####....",
    "....####.####....", ".##...#...#...##.", "####.........####", ".###....#....###.",
    ".###...###...###.", "......#####......", "......#####......", "....#########....",
    "....#########....", "...###########...", "...###########...", "....###...###....",
};
constexpr const char* kHeart[] = {".##.##.", "#######", "#######", ".#####.", "..###..", "...#..."};
constexpr const char* kDrop[] = {"..#..", "..#..", ".###.", "#####", "#####", ".###."};
constexpr const char* kRune[] = {"..#..", ".###.", "##.##", "#...#", "##.##", ".###.", "..#.."};
constexpr const char* kStar[] = {"...#...", "...#...", "..###..", "#######", "..###..", "...#...", "...#..."};
constexpr const char* kBook[] = {"####.####", "#...#...#", "#.#.#.#.#", "#.#.#.#.#", "#...#...#", ".#######."};
constexpr const char* kClock[] = {"..###..", ".#...#.", "#..+..#", "#..++.#", "#.....#", ".#...#.", "..###.."};
constexpr const char* kEye[] = {"...###...", ".##...##.", "#...#...#", ".##...##.", "...###..."};
constexpr const char* kTerminal[] = {"##...##", "#.....#", "#.#...#", "#..#..#", "#.#.#.#", "#.....#", "##...##"};
// Il narratore scrive: una penna che ha appena lasciato i suoi tre puntini.
constexpr const char* kQuill[] = {
    "+###.......", "#+####.....", ".##+###....", "...##+##...",
    ".....##+...", "........+..", ".........+.", "+.+.+.....+",
};

}  // namespace

DialogBox::FrameStyle DialogBox::frame_style(Frame frame, uint32_t ticks) {
  constexpr uint16_t kCat = kCatOrange, kKiss = 0xF94A, kRain = 0x5D9F, kMana = 0xA29F;
  constexpr uint16_t kParchment = 0xD5F2, kObserver = 0x4ED5, kSystem = 0x9E7F, kClockHands = 0xFFE0;
  constexpr uint16_t kNarratorGrey = 0xACF1, kNarratorInk = 0xEF19;
  using B = Border;
  switch (frame) {
    case Frame::Cat:
      return {kPaw, 17, 16, 1, kCat, 0, B::Jagged, 2};
    case Frame::CatEgg: {
      const int phase = static_cast<int>(ticks % kCatTintTicks);
      const int step = phase < kCatTintTicks / 2 ? phase : kCatTintTicks - phase;
      return {kPaw, 17, 16, 1, mix565(kCatOrange, kCatPurple, step, kCatTintTicks / 2), 0, B::Jagged, 2};
    }
    case Frame::Kiss:
      return {kHeart, 7, 6, 2, kKiss, 0, B::Stepped, 3};
    case Frame::Rain:
      return {kDrop, 5, 6, 2, kRain, 0, B::Jagged, 2};
    case Frame::Mana:
      return {kRune, 5, 7, 2, kMana, 0, B::Stepped, 3};
    case Frame::Bia:
      return {kStar, 7, 7, 2, kMana, 0, B::Stepped, 2};
    case Frame::Librarian:
      return {kBook, 9, 6, 2, kParchment, 0, B::Stepped, 2};
    case Frame::Clockkeeper:
      return {kClock, 7, 7, 2, kRain, kClockHands, B::Stepped, 2};
    case Frame::Observer:
      return {kEye, 9, 5, 2, kObserver, 0, B::Stepped, 2};
    case Frame::System:
      return {kTerminal, 7, 7, 2, kSystem, 0, B::Stepped, 2};
    case Frame::Plain:
    case Frame::Narrator:
      break;
  }
  return {kQuill, 11, 8, 2, kNarratorGrey, kNarratorInk, B::Dashed, 2};
}

void DialogBox::draw_frame(Canvas& canvas, int y, Frame frame, uint32_t ticks) {
  if (frame == Frame::Plain) {
    canvas.fill_rect(kX, y, kWidth, kHeight, TFT_WHITE);
    canvas.fill_rect(kX + kBorder, y + kBorder, kWidth - 2 * kBorder, kHeight - 2 * kBorder, TFT_BLACK);
    return;
  }
  draw_frame(canvas, y, frame_style(frame, ticks));
}

int DialogBox::motif_x(const FrameStyle& style, uint8_t slot) {
  const int width = style.width * style.scale;
  if (slot == kMotifRight) return kX + kWidth - 24 - width;
  if (slot == kMotifCenter) return kX + (kWidth - width) / 2;
  return kX + 24;
}

void DialogBox::draw_frame(Canvas& canvas, int y, const FrameStyle& style, uint8_t motifs) {
  canvas.fill_rect(kX, y, kWidth, kHeight, TFT_BLACK);
  draw_border(canvas, kX, y, kWidth, kHeight, style);
  const int height = style.height * style.scale;
  const uint8_t slots[] = {kMotifLeft, kMotifRight, kMotifCenter};
  for (int side = 0; side < 2; ++side) {
    const int yy = side ? y + kHeight - height : y;
    for (int i = 0; i < style.count && i < 3; ++i) {
      if (motifs & slots[i]) draw_motif(canvas, motif_x(style, slots[i]), yy, style);
    }
  }
}

void DialogBox::draw_border(Canvas& canvas, int x, int y, int w, int h, const FrameStyle& style) {
  if (!canvas.touches(y, h)) return;
  const uint16_t second = style.accent ? style.accent : style.color;
  switch (style.border) {
    case Border::Jagged:
      jagged_frame(canvas, x, y, w, h, style.color);
      break;
    case Border::Stepped:
      stepped_frame(canvas, x, y, w, h, style.color);
      break;
    case Border::Dashed:
      dashed_frame(canvas, x, y, w, h, style.color);
      break;
    case Border::Double:
      double_frame(canvas, x, y, w, h, style.color, second);
      break;
    case Border::Riveted:
      riveted_frame(canvas, x, y, w, h, style.color, second);
      break;
    case Border::Wavy:
      wavy_frame(canvas, x, y, w, h, style.color);
      break;
    case Border::Scroll:
      scroll_frame(canvas, x, y, w, h, style.color, second);
      break;
  }
}

void DialogBox::draw_motif(Canvas& canvas, int x, int y, const FrameStyle& style, int scale) {
  if (scale < 1) scale = style.scale;
  if (!canvas.touches(y, style.height * scale)) return;
  canvas.fill_rect(x, y, style.width * scale, style.height * scale, TFT_BLACK);
  for (int row = 0; row < style.height; ++row) {
    for (int col = 0; col < style.width; ++col) {
      const char c = style.rows[row][col];
      if (c == '#') canvas.fill_rect(x + col * scale, y + row * scale, scale, scale, style.color);
      if (c == '+' && style.accent) canvas.fill_rect(x + col * scale, y + row * scale, scale, scale, style.accent);
    }
  }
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
  int tx = 0, ty = 0;
  const bool tap = input.clicked(tx, ty);

  if (page_complete()) {
    if (input.pressed(platform::BTN_A) || tap) {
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
  if (style_) draw_frame(canvas, y, *style_);
  else draw_frame(canvas, y, frame_, ticks_ - opened_at_);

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
