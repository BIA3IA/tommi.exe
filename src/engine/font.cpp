#include "font.h"

#include "../generated/font_main.h"

namespace engine {

namespace {

namespace gf = gen::font;

const gf::Glyph* find(uint32_t cp) {
  int lo = 0;
  int hi = gf::kGlyphCount - 1;
  while (lo <= hi) {
    const int mid = (lo + hi) / 2;
    const uint32_t value = gf::kGlyphs[mid].codepoint;
    if (value == cp) return &gf::kGlyphs[mid];
    if (value < cp) {
      lo = mid + 1;
    } else {
      hi = mid - 1;
    }
  }
  return nullptr;
}

const gf::Glyph& glyph_for(uint32_t cp) {
  const gf::Glyph* g = find(cp);
  return g ? *g : gf::kGlyphs[gf::kFallbackIndex];
}

}  // namespace

uint32_t Font::decode_utf8(const char*& s) {
  const auto* p = reinterpret_cast<const uint8_t*>(s);
  const uint8_t lead = p[0];
  if (lead == 0) return 0;
  if (lead < 0x80) {
    ++s;
    return lead;
  }

  uint32_t cp;
  int extra;
  if ((lead & 0xE0) == 0xC0) {
    cp = lead & 0x1F;
    extra = 1;
  } else if ((lead & 0xF0) == 0xE0) {
    cp = lead & 0x0F;
    extra = 2;
  } else if ((lead & 0xF8) == 0xF0) {
    cp = lead & 0x07;
    extra = 3;
  } else {
    ++s;  // byte di continuazione isolato o non valido
    return kInvalid;
  }
  for (int i = 1; i <= extra; ++i) {
    const uint8_t next = p[i];
    if ((next & 0xC0) != 0x80) {
      s += i;  // non consuma `next`: potrebbe essere l'inizio del carattere dopo (o la fine)
      return kInvalid;
    }
    cp = (cp << 6) | (next & 0x3F);
  }
  s += extra + 1;
  return cp;
}

bool Font::has_glyph(uint32_t cp) { return find(cp) != nullptr; }

uint32_t Font::resolve(uint32_t cp) { return has_glyph(cp) ? cp : kFallback; }

int Font::advance(uint32_t cp) { return glyph_for(cp).advance; }

int Font::line_height() { return gf::kLineHeight; }

int Font::text_width(const char* utf8) {
  int width = 0;
  while (const uint32_t cp = decode_utf8(utf8)) width += advance(cp);
  return width;
}

void Font::draw_glyph(Canvas& canvas, int x, int y, uint32_t cp, uint16_t color, int scale) {
  const int top = y - gf::kTop * scale;
  if (!canvas.touches(top, gf::kCellHeight * scale)) return;
  const gf::Glyph& g = glyph_for(cp);
  const int stride = (g.width + 7) / 8;
  const uint8_t* row = gf::kBitmap + g.offset;
  for (int r = 0; r < gf::kCellHeight; ++r, row += stride) {
    // A segmenti orizzontali: meno chiamate che un pixel alla volta.
    int run_start = -1;
    for (int c = 0; c <= g.width; ++c) {
      const bool on = c < g.width && (row[c >> 3] & (0x80 >> (c & 7)));
      if (on && run_start < 0) {
        run_start = c;
      } else if (!on && run_start >= 0) {
        canvas.fill_rect(x + run_start * scale, top + r * scale, (c - run_start) * scale, scale, color);
        run_start = -1;
      }
    }
  }
}

int Font::draw_text(Canvas& canvas, int x, int y, const char* utf8, uint16_t color, int scale) {
  int pen = x;
  while (const uint32_t cp = decode_utf8(utf8)) {
    draw_glyph(canvas, pen, y, cp, color, scale);
    pen += advance(cp) * scale;
  }
  return pen - x;
}

void Font::draw_centered(Canvas& canvas, int x, int width, int y, const char* utf8, uint16_t color, int scale) {
  draw_text(canvas, x + (width - text_width(utf8) * scale) / 2, y, utf8, color, scale);
}

}  // namespace engine
