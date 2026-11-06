#pragma once

#include "../generated/images.h"
#include "canvas.h"

namespace engine {

struct ImageRect {
  int x = 0;
  int y = 0;
  int w = -1;  // -1: fino al bordo
  int h = -1;
};

// L'indice 0 della palette è trasparente. scale ingrandisce ogni pixel scale×scale.
// Non disegna i fogli di sprite (image.frames): per quelli c'è draw_frame.
void draw_image(Canvas& canvas, const gen::img::Image& image, int x, int y, ImageRect src = {},
                bool flip_h = false, int scale = 1);

// Fotogramma (colonna, riga) di un foglio di sprite, con i piedi in (x, y).
void draw_frame(Canvas& canvas, const gen::img::Image& sheet, int column, int row, int x, int y,
                bool flip_h = false);

}  // namespace engine
