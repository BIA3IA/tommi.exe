#pragma once

#include <cstdint>

#include "../engine/canvas.h"
#include "../engine/dialog_box.h"

namespace game::cat_face {

using engine::Canvas;
using engine::DialogBox;

// Il muso del gatto nel buio: due occhi in pixel art da celle di 9 px e il naso. Lo stesso
// disegno nel prologo, nel finale, nella stanza dell'osservatore e nel companion.
constexpr int kCell = 9;
constexpr int kEyeW = 16;
constexpr int kEyeH = 14;
// Tra un occhio e l'altro c'è circa mezzo occhio, come in un muso di gatto vero.
constexpr int kEyeGap = 210;
constexpr int kNosePixel = 4;
constexpr int kNoseCols = 17;
constexpr int kNoseRows = 10;
constexpr int kNoseDrop = 44;  // il naso parte qui sotto il centro degli occhi, nell'incavo tra i due
// Ingombro del muso rispetto al centro degli occhi.
constexpr int kTop = -kEyeH * kCell / 2;
constexpr int kBottom = kNoseDrop + kNoseRows * kNosePixel;
constexpr int kBoxMargin = 6;
// Il centro degli occhi sopra un riquadro di dialogo in basso.
constexpr int kAboveBottomBox = DialogBox::box_y(false) - kBoxMargin - kBottom;

constexpr uint16_t kIris = DialogBox::kCatOrange;
constexpr uint16_t kRim = 0xC920;

enum class Shape : uint8_t { Open, Happy, Content, Closed, Dizzy, Grumpy };

struct Look {
  Shape shape = Shape::Open;
  bool wink = false;   // solo l'occhio sinistro (sullo schermo) fa "^"
  bool cross = false;  // curioso: guarda verso il naso
  float open = 1.0f;   // quanta parte dell'occhio non è coperta dalla palpebra
  // Pupilla larga pupil_w e alta pupil_h celle per lato.
  int pupil_w = 3;
  int pupil_h = 4;
  int look_x = 0;
  int look_y = 0;
  uint16_t iris = kIris;
  uint16_t rim = kRim;
  uint32_t ticks = 0;  // fa girare la spirale
};

// Gli occhi a metà, come quando sta per addormentarsi.
constexpr Look half_closed() {
  Look look;
  look.open = 0.45f;
  return look;
}

void draw_eye(Canvas& canvas, int cx, int cy, bool left, const Look& look);
void draw_nose(Canvas& canvas, int y0);
// Occhi e naso centrati sullo schermo; eye_y è il centro degli occhi.
void draw(Canvas& canvas, int eye_y, const Look& look);

}  // namespace game::cat_face
