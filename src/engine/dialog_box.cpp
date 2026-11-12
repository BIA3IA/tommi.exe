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

void motif(Canvas& canvas, int x, int y, const char* const* rows, int width, int height, uint16_t color,
           int scale = 2) {
  if (!canvas.touches(y, height * scale)) return;
  canvas.fill_rect(x, y, width * scale, height * scale, TFT_BLACK);
  for (int row = 0; row < height; ++row) {
    for (int col = 0; col < width; ++col) {
      if (rows[row][col] == '#') canvas.fill_rect(x + col * scale, y + row * scale, scale, scale, color);
    }
  }
}

void jagged_frame(Canvas& canvas, int y, uint16_t color) {
  constexpr int x = DialogBox::kX, w = DialogBox::kWidth, h = DialogBox::kHeight;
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

void stepped_frame(Canvas& canvas, int y, uint16_t color) {
  constexpr int x = DialogBox::kX, w = DialogBox::kWidth, h = DialogBox::kHeight;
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

}  // namespace

void DialogBox::open(const Line& line) {
  TextLayout::Options options;
  options.max_width = (kWidth - text_left(line.portrait != nullptr) - kRightPadding) / kTextScale;
  options.asterisk = line.asterisk;
  options.cat_name = line.cat_name;
  layout_.layout(line.text, options);

  portrait_ = line.portrait;
  frame_ = line.frame;
  opened_at_ = ticks_;
  default_speed_ = line.speed > 0 ? line.speed : 1;
  page_ = 0;
  shown_ = 0;
  wait_ = layout_.lead_pause();
  open_ = true;
}

void DialogBox::draw_frame(Canvas& canvas, int y, Frame frame, uint32_t ticks) {
  if (frame == Frame::Plain) {
    canvas.fill_rect(kX, y, kWidth, kHeight, TFT_WHITE);
    canvas.fill_rect(kX + kBorder, y + kBorder, kWidth - 2 * kBorder, kHeight - 2 * kBorder, TFT_BLACK);
    return;
  }
  canvas.fill_rect(kX, y, kWidth, kHeight, TFT_BLACK);
  constexpr uint16_t kCat = kCatOrange, kKiss = 0xF94A, kRain = 0x5D9F, kMana = 0xA29F;
  constexpr uint16_t kParchment = 0xD5F2, kObserver = 0x4ED5, kSystem = 0x9E7F, kClockHands = 0xFFE0;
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
  constexpr const char* kClock[] = {"..###..", ".#...#.", "#.....#", "#.....#", "#.....#", ".#...#.", "..###.."};
  constexpr const char* kEye[] = {"...###...", ".##...##.", "#...#...#", ".##...##.", "...###..."};
  constexpr const char* kTerminal[] = {"##...##", "#.....#", "#.#...#", "#..#..#", "#.#.#.#", "#.....#", "##...##"};
  struct FrameMotif {
    const char* const* rows;
    int width, height, scale;
    uint16_t color;
  };
  FrameMotif mark = {kRune, 5, 7, 2, kMana};
  switch (frame) {
    case Frame::Cat:
      mark = {kPaw, 17, 16, 1, kCat};
      break;
    case Frame::CatEgg: {
      const int phase = static_cast<int>(ticks % kCatTintTicks);
      const int step = phase < kCatTintTicks / 2 ? phase : kCatTintTicks - phase;
      mark = {kPaw, 17, 16, 1, mix565(kCatOrange, kCatPurple, step, kCatTintTicks / 2)};
      break;
    }
    case Frame::Kiss:
      mark = {kHeart, 7, 6, 2, kKiss};
      break;
    case Frame::Rain:
      mark = {kDrop, 5, 6, 2, kRain};
      break;
    case Frame::Mana:
      break;
    case Frame::Bia:
      mark = {kStar, 7, 7, 2, kMana};
      break;
    case Frame::Librarian:
      mark = {kBook, 9, 6, 2, kParchment};
      break;
    case Frame::Clockkeeper:
      mark = {kClock, 7, 7, 2, kRain};
      break;
    case Frame::Observer:
      mark = {kEye, 9, 5, 2, kObserver};
      break;
    case Frame::System:
      mark = {kTerminal, 7, 7, 2, kSystem};
      break;
    case Frame::Plain:
      break;
  }
  if (frame == Frame::Cat || frame == Frame::CatEgg || frame == Frame::Rain) {
    jagged_frame(canvas, y, mark.color);
  } else {
    stepped_frame(canvas, y, mark.color);
  }
  const int width = mark.width * mark.scale, height = mark.height * mark.scale;
  for (int side = 0; side < 2; ++side) {
    const int yy = side ? y + kHeight - height : y;
    const int xx[] = {kX + 24, kX + kWidth - 24 - width, kX + (kWidth - width) / 2};
    const int count = frame == Frame::Kiss || frame == Frame::Mana ? 3 : 2;
    for (int i = 0; i < count; ++i) {
      motif(canvas, xx[i], yy, mark.rows, mark.width, mark.height, mark.color, mark.scale);
      if (frame == Frame::Clockkeeper) {
        canvas.fill_rect(xx[i] + 6, yy + 4, 2, 4, kClockHands);
        canvas.fill_rect(xx[i] + 6, yy + 6, 4, 2, kClockHands);
      }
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
  draw_frame(canvas, y, frame_, ticks_ - opened_at_);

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
