#include "image.h"

#include <algorithm>

namespace engine {

void draw_image(Canvas& canvas, const gen::img::Image& image, int x, int y, ImageRect src, bool flip_h,
                int scale) {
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
    for (int dx = x0; dx < x1; ++dx) {
      const int sx = (dx - x) / scale;
      const uint8_t index = row[flip_h ? src_w - 1 - sx : sx];
      if (index != 0) out[dx] = image.palette[index];
    }
  }
}

void draw_frame(Canvas& canvas, const gen::img::Image& sheet, int column, int row, int x, int y,
                bool flip_h) {
  const int ax = flip_h ? sheet.frame_w - 1 - sheet.anchor_x : sheet.anchor_x;
  draw_image(canvas, sheet, x - ax, y - sheet.anchor_y,
             {column * sheet.frame_w, row * sheet.frame_h, sheet.frame_w, sheet.frame_h}, flip_h);
}

}  // namespace engine
