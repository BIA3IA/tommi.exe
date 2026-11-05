#pragma once

#include <cstdint>

namespace engine {

struct LaidGlyph {
  uint16_t cp;
  uint16_t pause_after;  // in tick
  uint8_t x;
  uint8_t line;          // dentro la pagina
  uint8_t speed;         // 0: velocità del personaggio
  bool shake;
};

// Valido fino al prossimo layout().
struct GlyphSpan {
  const LaidGlyph* data = nullptr;
  int size = 0;

  const LaidGlyph* begin() const { return data; }
  const LaidGlyph* end() const { return data + size; }
  const LaidGlyph& operator[](int i) const { return data[i]; }
};

// Comandi nel testo:
//   {p:ms}            pausa dopo il carattere precedente
//   {s:n}             n lettere per tick fino al prossimo a capo esplicito; {s:0} torna normale
//   {shake} {/shake}  lettere che tremano
//   {CAT_NAME}
// Un comando sconosciuto resta scritto com'è, così l'errore si vede.
//
// "\n" va a capo; "\n* " va a capo con un nuovo asterisco invece del rientro.
// Ogni pagina ricomincia con "* ".
class TextLayout {
 public:
  static constexpr int kMaxLines = 3;
  static constexpr int kMaxPages = 8;
  static constexpr int kMaxGlyphs = kMaxPages * kMaxLines * 45;
  static constexpr int kMaxWidth = 255;  // x a 8 bit
  static constexpr int kTicksPerSecond = 30;
  static constexpr uint16_t kLongPause = 9;   // . ! ? …
  static constexpr uint16_t kShortPause = 4;  // , ; :

  struct Options {
    int max_width = 210;
    bool asterisk = true;
    const char* cat_name = "";
  };

  void layout(const char* text, const Options& options);

  // Il testo non ci stava ed è stato tagliato.
  bool overflow() const { return overflow_; }
  int page_count() const { return page_count_; }
  GlyphSpan page(int i) const;
  int page_glyph_count(int i) const { return page(i).size; }
  int page_line_count(int i) const;
  int glyph_count() const { return count_; }
  // Un {p:ms} prima del primo carattere.
  uint16_t lead_pause() const { return lead_pause_; }

 private:
  static constexpr int kMaxWord = 48;
  static constexpr int kMaxSpaces = 4;

  void feed(uint32_t cp);
  bool command(const char* begin, const char* end);
  void explicit_newline(const char*& p);
  void flush_word();
  void drop_spaces();
  void add_pause(uint16_t ticks);
  void new_line();
  bool ensure_line();
  void emit(const LaidGlyph& g);
  void apply_punctuation_pauses();

  LaidGlyph glyphs_[kMaxGlyphs];
  int count_ = 0;
  int page_start_[kMaxPages + 1] = {};
  int page_count_ = 0;
  uint16_t lead_pause_ = 0;
  bool overflow_ = false;

  Options options_;
  int indent_ = 0;
  int x_ = 0;
  int line_ = 0;  // dall'inizio del testo, non della pagina
  bool line_started_ = false;
  bool line_has_content_ = false;
  bool bullet_ = false;
  bool shake_ = false;
  uint8_t speed_ = 0;
  LaidGlyph word_[kMaxWord];
  int word_len_ = 0;
  LaidGlyph spaces_[kMaxSpaces];
  int spaces_len_ = 0;
};

}  // namespace engine
