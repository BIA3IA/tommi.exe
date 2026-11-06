#pragma once

#include <cstdint>

#include "../engine/canvas.h"

namespace game {

// Lo scaffale dei nomi: books[i] è il libro al posto i+1 (1..5 = N, A, Y, R, U, 0 = scaffale chiuso),
// held il posto del libro sfilato (0 nessuno).
struct LibraryShelf {
  uint8_t books[5] = {};
  uint8_t held = 0;
};

void draw_library_background(engine::Canvas& canvas, bool memory_1, const LibraryShelf& shelf = {});

}  // namespace game
