#include "image.h"

#include <algorithm>

namespace engine {

void draw_image(Canvas& canvas, const gen::img::Image& image, int x, int y, ImageRect src, bool flip_h,
                int scale) {
  if (image.frames) return;  // i fogli di sprite sono a tratti: solo draw_frame li sa leggere
  const int src_w = src.w < 0 ? image.width - src.x : src.w;
  const int src_h = src.h < 0 ? image.height - src.y : src.h;
  const int w = src_w * scale;
  const int h = src_h * scale;

  const int x0 = std::max(x, 0);
  const int x1 = std::min(x + w, Canvas::kWidth);
  const int y0 = std::max(y, canvas.top());
  const int y1 = std::min(y + h, canvas.bottom());
  if (x0 >= x1 || y0 >= y1) return;

  for (int dy = y0; dy < y1; ++dy) {
    const uint8_t* row = image.pixels + (src.y + (dy - y) / scale) * image.width + src.x;
    uint16_t* out = canvas.row(dy);
    if (scale == 1 && !flip_h) {
      // Tile e scenografie: niente divisione né specchio per pixel.
      const uint8_t* in = row + (x0 - x);
      for (int dx = x0; dx < x1; ++dx, ++in) {
        if (*in != 0) out[dx] = image.palette[*in];
      }
      continue;
    }
    for (int dx = x0; dx < x1; ++dx) {
      const int sx = (dx - x) / scale;
      const uint8_t index = row[flip_h ? src_w - 1 - sx : sx];
      if (index != 0) out[dx] = image.palette[index];
    }
  }
}

void draw_frame(Canvas& canvas, const gen::img::Image& sheet, int column, int row, int x, int y,
                bool flip_h) {
  const int fw = sheet.frame_w;
  const int fh = sheet.frame_h;
  const int ax = flip_h ? fw - 1 - sheet.anchor_x : sheet.anchor_x;
  const int left = x - ax;
  const int top = y - sheet.anchor_y;
  if (!sheet.frames) {
    draw_image(canvas, sheet, left, top, {column * fw, row * fh, fw, fh}, flip_h);
    return;
  }

  const int y0 = std::max(top, canvas.top());
  const int y1 = std::min(top + fh, canvas.bottom());
  if (y0 >= y1 || left >= Canvas::kWidth || left + fw <= 0) return;

  // Ogni riga è (inizio, lunghezza) del tratto opaco; i pixel dei tratti seguono tutte le coppie.
  const uint8_t* spans = sheet.pixels + sheet.frames[row * (sheet.width / fw) + column];
  const uint8_t* src = spans + 2 * fh;
  for (int fy = 0; fy < y0 - top; ++fy) src += spans[2 * fy + 1];

  for (int dy = y0; dy < y1; ++dy) {
    const int start = spans[2 * (dy - top)];
    const int len = spans[2 * (dy - top) + 1];
    uint16_t* out = canvas.row(dy);
    // Il pixel i del tratto va in left + start + i, o in left + fw - 1 - start - i se specchiato.
    const int from = flip_h ? left + fw - start - len : left + start;
    const int x0 = std::max(from, 0);
    const int x1 = std::min(from + len, Canvas::kWidth);
    for (int dx = x0; dx < x1; ++dx) {
      const uint8_t index = src[flip_h ? from + len - 1 - dx : dx - from];
      if (index != 0) out[dx] = sheet.palette[index];
    }
    src += len;
  }
}

}  // namespace engine
