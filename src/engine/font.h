#pragma once

#include <cstdint>

#include "canvas.h"

namespace engine {

// I caratteri che il font non ha diventano '?'.
class Font {
 public:
  static constexpr uint32_t kFallback = '?';
  static constexpr uint32_t kInvalid = 0xFFFD;

  // 0 a fine stringa (senza avanzare), kInvalid per UTF-8 rotto.
  static uint32_t decode_utf8(const char*& s);

  static bool has_glyph(uint32_t cp);
  static uint32_t resolve(uint32_t cp);

  // Comprende 1 px di spaziatura.
  static int advance(uint32_t cp);
  static int line_height();
  static int text_width(const char* utf8);

  // Gli accenti delle maiuscole escono fino a 2 px (per scale) sopra `y`.
  static void draw_glyph(Canvas& canvas, int x, int y, uint32_t cp, uint16_t color, int scale = 1);
  // Una riga, senza comandi. Restituisce la larghezza.
  static int draw_text(Canvas& canvas, int x, int y, const char* utf8, uint16_t color, int scale = 1);
  // Centrata nella colonna [x, x + width).
  static void draw_centered(Canvas& canvas, int x, int width, int y, const char* utf8, uint16_t color,
                            int scale = 1);
};

}  // namespace engine
