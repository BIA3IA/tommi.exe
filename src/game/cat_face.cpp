#include "cat_face.h"

#include <cmath>

namespace game::cat_face {

namespace {

constexpr uint16_t kNose = 0x1082;
constexpr uint16_t kShine = 0xFFFC;
constexpr uint16_t kPupil = 0x0841;
constexpr float kPi = 3.14159265f;

constexpr const char* kNoseShape[kNoseRows] = {
    "...###########...", "..#############..", ".###############.", "#################", "#################",
    ".###############.", "..#############..", "...###########...", ".....#######.....", "......#####......",
};

}  // namespace

void draw_nose(Canvas& c, int y0) {
  constexpr int x0 = Canvas::kWidth / 2 - kNoseCols * kNosePixel / 2;
  if (!c.touches(y0, kNoseRows * kNosePixel)) return;
  for (int r = 0; r < kNoseRows; ++r) {
    for (int k = 0; k < kNoseCols; ++k) {
      if (kNoseShape[r][k] != '#') continue;
      c.fill_rect(x0 + k * kNosePixel, y0 + r * kNosePixel, kNosePixel, kNosePixel, kNose);
    }
  }
}

void draw_eye(Canvas& c, int cx, int cy, bool left, const Look& look) {
  const int x0 = cx - kEyeW * kCell / 2;
  const int y0 = cy - kEyeH * kCell / 2;
  if (!c.touches(y0, kEyeH * kCell)) return;

  const Shape shape = look.wink && left ? Shape::Happy : look.shape;
  const int pw = look.pupil_w, ph = look.pupil_h;
  const int look_x = look.cross ? (left ? 2 : -2) : look.look_x;
  const uint16_t iris = look.iris, rim = look.rim;

  for (int j = 0; j < kEyeH; ++j) {
    if (!c.touches(y0 + j * kCell, kCell)) continue;
    for (int i = 0; i < kEyeW; ++i) {
      const float nx = (i + 0.5f - kEyeW / 2.0f) / (kEyeW / 2.0f);
      const float ny = (j + 0.5f - kEyeH / 2.0f) / (kEyeH / 2.0f);
      uint16_t color = 0;
      if (shape == Shape::Happy) {
        // Occhi a "^": un arco sottile.
        const float arc = -0.35f + 0.9f * nx * nx;
        if (nx * nx < 0.8f && ny > arc - 0.25f && ny < arc + 0.15f) color = iris;
      } else if (shape == Shape::Content) {
        // Accarezzato: archetti all'insù.
        const float arc = -0.25f + 0.65f * nx * nx;
        if (nx * nx < 0.75f && ny > arc - 0.12f && ny < arc + 0.12f) color = iris;
      } else if (shape == Shape::Closed) {
        if (nx * nx < 0.85f && ny > -0.05f && ny < 0.15f) color = rim;
      } else if (shape == Shape::Dizzy) {
        // Spirale che gira, come un gatto dei cartoni dopo una giostra.
        const float r = nx * nx + ny * ny;
        if (r <= 1.0f) {
          color = r > 0.78f ? rim : iris;
          const float turn = std::atan2(ny, nx) / (2 * kPi);
          const float s = std::sqrt(r) * 3.0f + turn + look.ticks / 12.0f;
          if (s - std::floor(s) < 0.4f && r < 0.7f) color = kPupil;
        }
      } else {
        const bool grumpy = shape == Shape::Grumpy;
        const float r = nx * nx + ny * ny;
        // Imbronciato: la palpebra scende di traverso, più bassa verso il naso.
        const float lid = grumpy ? -0.15f + (left ? 0.45f : -0.45f) * nx : 1.0f - 2.0f * look.open;
        if (r <= 1.0f && grumpy && ny >= lid - 0.14f && ny < lid) color = rim;
        if (r <= 1.0f && ny >= lid) {
          color = r > 0.78f ? rim : iris;
          const int di = i - kEyeW / 2 - look_x, dj = j - kEyeH / 2 - look.look_y;
          const bool in_pupil = di >= -pw && di < pw && dj >= -ph && dj < ph;
          const bool corner = (di == -pw || di == pw - 1) && (dj == -ph || dj == ph - 1);
          if (in_pupil && !corner) {
            color = kPupil;
            // Due riflessi dentro la pupilla: uno grande in alto a destra, uno piccolo in basso.
            if (look.open > 0.9f && pw >= 2) {
              if (di >= pw - 2 && dj >= -ph + 1 && dj <= -ph + 2) color = kShine;
              if (di == -pw && dj == ph - 2) color = kShine;
            }
          }
        }
      }
      if (color) c.fill_rect(x0 + i * kCell, y0 + j * kCell, kCell, kCell, color);
    }
  }
}

void draw(Canvas& c, int eye_y, const Look& look) {
  draw_eye(c, Canvas::kWidth / 2 - kEyeGap / 2, eye_y, true, look);
  draw_eye(c, Canvas::kWidth / 2 + kEyeGap / 2, eye_y, false, look);
  draw_nose(c, eye_y + kNoseDrop);
}

}  // namespace game::cat_face
