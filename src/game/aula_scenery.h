#pragma once

#include <array>

#include "../engine/canvas.h"

namespace game {

struct AulaState {
  // Fila 1L, 1R, 2L, 2R, 3L, 3R, 4L, 4R: guardando la cattedra.
  std::array<bool, 8> pc_on{};
  // Dopo il primo percorso sbagliato la slide si guasta: colori dei monitor e freccia girata.
  bool slide_glitched = false;
};

void draw_aula_background(engine::Canvas& canvas, const AulaState& state);
void draw_aula_objects(engine::Canvas& canvas, int min_y, int max_y, const AulaState& state);

}  // namespace game
