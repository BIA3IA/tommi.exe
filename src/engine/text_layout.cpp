#include "text_layout.h"

#include "font.h"

namespace engine {

namespace {

constexpr int kMaxCommand = 16;  // oltre questa lunghezza una '{' è testo normale

uint16_t punctuation_pause(uint32_t cp) {
  switch (cp) {
    case '.':
    case '!':
    case '?':
    case 0x2026:  // …
      return TextLayout::kLongPause;
    case ',':
    case ';':
    case ':':
      return TextLayout::kShortPause;
    default:
      return 0;
  }
}

// Caratteri che chiudono una frase: la pausa della punteggiatura passa dopo di loro.
bool is_closing(uint32_t cp) {
  switch (cp) {
    case ')':
    case ']':
    case '}':
    case '"':
    case '\'':
    case 0x2019:  // ’
    case 0x201D:  // ”
      return true;
    default:
      return false;
  }
}

bool is_digit(uint32_t cp) { return cp >= '0' && cp <= '9'; }

uint16_t add_saturating(uint16_t a, uint32_t b) {
  const uint32_t sum = a + b;
  return sum > 0xFFFF ? 0xFFFF : static_cast<uint16_t>(sum);
}

bool matches(const char* begin, const char* end, const char* word) {
  while (begin < end && *word && *begin == *word) {
    ++begin;
    ++word;
  }
  return begin == end && *word == 0;
}

bool parse_number(const char* begin, const char* end, uint32_t& out) {
  if (begin == end) return false;
  out = 0;
  for (const char* p = begin; p < end; ++p) {
    if (*p < '0' || *p > '9') return false;
    if (out < 1000000) out = out * 10 + static_cast<uint32_t>(*p - '0');
  }
  return true;
}

// Salta "* " all'inizio di una riga (l'asterisco lo mette il layout).
bool skip_bullet(const char*& p) {
  if (p[0] == '*' && p[1] == ' ') {
    p += 2;
    return true;
  }
  return false;
}

}  // namespace

void TextLayout::layout(const char* text, const Options& options) {
  options_ = options;
  if (options_.max_width > kMaxWidth) options_.max_width = kMaxWidth;
  if (!options_.cat_name) options_.cat_name = "";
  indent_ = options_.asterisk ? Font::advance('*') + Font::advance(' ') : 0;

  count_ = 0;
  page_count_ = 0;
  lead_pause_ = 0;
  overflow_ = false;
  x_ = 0;
  line_ = 0;
  line_started_ = false;
  line_has_content_ = false;
  bullet_ = false;
  shake_ = false;
  speed_ = 0;
  word_len_ = 0;
  spaces_len_ = 0;

  const char* p = text ? text : "";
  if (options_.asterisk) skip_bullet(p);  // "* " scritto a mano: non raddoppiarlo

  while (*p && !overflow_) {
    if (*p == '{') {
      const char* end = p + 1;
      while (*end && *end != '}' && end - p <= kMaxCommand) ++end;
      if (*end == '}' && command(p + 1, end)) {
        p = end + 1;
        continue;
      }
    }
    if (p[0] == '\\' && p[1] == 'n') {
      p += 2;
      explicit_newline(p);
      continue;
    }
    const uint32_t cp = Font::decode_utf8(p);
    if (cp == '\n') {
      explicit_newline(p);
    } else if (cp != '\r') {
      feed(cp);
    }
  }
  flush_word();
  drop_spaces();

  page_start_[page_count_] = count_;
  apply_punctuation_pauses();
}

GlyphSpan TextLayout::page(int i) const {
  GlyphSpan span;
  if (i < 0 || i >= page_count_) return span;
  span.data = glyphs_ + page_start_[i];
  span.size = page_start_[i + 1] - page_start_[i];
  return span;
}

int TextLayout::page_line_count(int i) const {
  const GlyphSpan span = page(i);
  return span.size == 0 ? 0 : span[span.size - 1].line + 1;
}

void TextLayout::feed(uint32_t cp) {
  if (overflow_) return;
  LaidGlyph g = {};
  g.cp = static_cast<uint16_t>(Font::resolve(cp));
  g.speed = speed_;
  g.shake = shake_;

  if (cp == ' ') {
    flush_word();
    if (spaces_len_ < kMaxSpaces) {
      spaces_[spaces_len_++] = g;
    }
    return;
  }
  if (word_len_ == kMaxWord) {
    flush_word();  // parola lunghissima: va a capo a pezzi
    if (overflow_) return;
  }
  word_[word_len_++] = g;
}

bool TextLayout::command(const char* begin, const char* end) {
  uint32_t value = 0;
  if (matches(begin, end, "shake")) {
    shake_ = true;
  } else if (matches(begin, end, "/shake")) {
    shake_ = false;
  } else if (matches(begin, end, "CAT_NAME")) {
    const char* name = options_.cat_name;
    while (const uint32_t cp = Font::decode_utf8(name)) {
      if (cp != '\n' && cp != '\r') feed(cp);
    }
  } else if (end - begin > 2 && begin[0] == 'p' && begin[1] == ':' && parse_number(begin + 2, end, value)) {
    const uint32_t ticks = (value * kTicksPerSecond + 500) / 1000;  // arrotondato al tick più vicino
    add_pause(ticks > 0xFFFF ? 0xFFFF : static_cast<uint16_t>(ticks));
  } else if (end - begin > 2 && begin[0] == 's' && begin[1] == ':' && parse_number(begin + 2, end, value)) {
    speed_ = static_cast<uint8_t>(value > 255 ? 255 : value);
  } else {
    return false;
  }
  return true;
}

void TextLayout::explicit_newline(const char*& p) {
  flush_word();
  drop_spaces();
  new_line();
  speed_ = 0;  // {s:n} vale fino all'a capo
  if (options_.asterisk && skip_bullet(p)) bullet_ = true;
}

void TextLayout::flush_word() {
  if (word_len_ == 0 || overflow_) return;
  if (!ensure_line()) return;

  int width = 0;
  for (int i = 0; i < word_len_; ++i) width += Font::advance(word_[i].cp);
  int spaces_width = 0;
  for (int i = 0; i < spaces_len_; ++i) spaces_width += Font::advance(spaces_[i].cp);

  const int max = options_.max_width;
  if (line_has_content_ && x_ + spaces_width + width > max) {
    // La parola non ci sta: gli spazi in mezzo spariscono e si va a capo.
    drop_spaces();
    new_line();
    if (!ensure_line()) return;
  } else {
    // Spazi tra due parole, o spazi voluti all'inizio di una riga.
    for (int i = 0; i < spaces_len_; ++i) emit(spaces_[i]);
    spaces_len_ = 0;
  }

  const bool fits = x_ + width <= max;
  for (int i = 0; i < word_len_ && !overflow_; ++i) {
    // Una parola più lunga della riga si spezza dove capita.
    if (!fits && line_has_content_ && x_ + Font::advance(word_[i].cp) > max) {
      new_line();
      if (!ensure_line()) return;
    }
    emit(word_[i]);
  }
  word_len_ = 0;
}

void TextLayout::drop_spaces() {
  // Gli spazi che spariscono a fine riga lasciano la loro pausa al carattere prima.
  for (int i = 0; i < spaces_len_; ++i) {
    if (spaces_[i].pause_after == 0) continue;
    if (count_ > 0) {
      glyphs_[count_ - 1].pause_after = add_saturating(glyphs_[count_ - 1].pause_after, spaces_[i].pause_after);
    } else {
      lead_pause_ = add_saturating(lead_pause_, spaces_[i].pause_after);
    }
  }
  spaces_len_ = 0;
}

void TextLayout::add_pause(uint16_t ticks) {
  LaidGlyph* target = nullptr;
  if (word_len_ > 0) {
    target = &word_[word_len_ - 1];
  } else if (spaces_len_ > 0) {
    target = &spaces_[spaces_len_ - 1];
  } else if (count_ > 0) {
    target = &glyphs_[count_ - 1];
  }
  if (target) {
    target->pause_after = add_saturating(target->pause_after, ticks);
  } else {
    lead_pause_ = add_saturating(lead_pause_, ticks);
  }
}

void TextLayout::new_line() {
  ++line_;
  line_started_ = false;
  line_has_content_ = false;
  x_ = 0;
}

bool TextLayout::ensure_line() {
  if (line_started_) return true;
  const int page = line_ / kMaxLines;
  if (page >= kMaxPages) {
    overflow_ = true;
    return false;
  }
  while (page_count_ <= page) page_start_[page_count_++] = count_;

  const bool bullet = options_.asterisk && (bullet_ || line_ % kMaxLines == 0);
  bullet_ = false;
  line_started_ = true;
  x_ = 0;
  if (bullet) {
    LaidGlyph g = {};
    g.cp = '*';
    emit(g);
    g.cp = ' ';
    emit(g);
  }
  x_ = indent_;
  line_has_content_ = false;  // l'asterisco non conta: la prima parola non va mai a capo
  return !overflow_;
}

void TextLayout::emit(const LaidGlyph& g) {
  if (count_ >= kMaxGlyphs) {
    overflow_ = true;
    return;
  }
  LaidGlyph& out = glyphs_[count_++];
  out = g;
  out.x = static_cast<uint8_t>(x_);
  out.line = static_cast<uint8_t>(line_ % kMaxLines);
  x_ += Font::advance(g.cp);
  line_has_content_ = true;
}

void TextLayout::apply_punctuation_pauses() {
  // La pausa va sull'ultimo carattere di un gruppo di punteggiatura ("...", "?!", ".”").
  // Niente pausa a fine testo, a fine pagina (si aspetta comunque il tasto) e prima di una cifra (3.14).
  int page = 0;
  uint16_t carry = 0;
  for (int i = 0; i < count_; ++i) {
    while (page + 1 < page_count_ && page_start_[page + 1] <= i) ++page;
    const uint32_t cp = glyphs_[i].cp;
    const uint16_t own = punctuation_pause(cp);
    if (own == 0 && !is_closing(cp)) {
      carry = 0;
      continue;
    }
    if (own > carry) carry = own;
    if (carry == 0) continue;

    const bool last_of_page = i + 1 == page_start_[page + 1];
    if (i + 1 == count_ || last_of_page) {
      carry = 0;
      continue;
    }
    const uint32_t next = glyphs_[i + 1].cp;
    if (punctuation_pause(next) || is_closing(next)) continue;
    if (!is_digit(next)) glyphs_[i].pause_after = add_saturating(glyphs_[i].pause_after, carry);
    carry = 0;
  }
}

}  // namespace engine
