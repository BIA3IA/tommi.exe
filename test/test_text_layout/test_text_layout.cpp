#include <unity.h>

#include <string>

#include "engine/font.h"
#include "engine/text_layout.h"

using engine::Font;
using engine::GlyphSpan;
using engine::TextLayout;

namespace {

TextLayout layout;

int width(const char* s) { return Font::text_width(s); }
int indent() { return Font::advance('*') + Font::advance(' '); }

TextLayout::Options plain(int max_width) {
  TextLayout::Options o;
  o.max_width = max_width;
  o.asterisk = false;
  return o;
}

TextLayout::Options bulleted(int max_width, const char* cat_name = "") {
  TextLayout::Options o;
  o.max_width = max_width;
  o.asterisk = true;
  o.cat_name = cat_name;
  return o;
}

// Testo di una pagina (solo ASCII), con '|' tra una riga e l'altra.
std::string page_text(int page) {
  std::string out;
  int line = 0;
  for (const auto& g : layout.page(page)) {
    while (line < g.line) {
      out += '|';
      ++line;
    }
    out += g.cp < 0x80 ? static_cast<char>(g.cp) : '#';
  }
  return out;
}

// Primo carattere con codepoint `cp` (a partire da `from`) in tutto il testo.
const engine::LaidGlyph* find(uint32_t cp, int from = 0) {
  int index = 0;
  for (int p = 0; p < layout.page_count(); ++p) {
    for (const auto& g : layout.page(p)) {
      if (g.cp == cp && index++ >= from) return &g;
    }
  }
  return nullptr;
}

}  // namespace

void setUp() {}
void tearDown() {}

void test_wraps_at_word_boundaries() {
  layout.layout("aaa bbb ccc", plain(width("aaa bbb")));
  TEST_ASSERT_EQUAL_INT(1, layout.page_count());
  TEST_ASSERT_EQUAL_STRING("aaa bbb|ccc", page_text(0).c_str());
  const auto* c = find('c');
  TEST_ASSERT_EQUAL_INT(1, c->line);
  TEST_ASSERT_EQUAL_INT(0, c->x);

  // Un pixel in meno e anche "bbb" va a capo.
  layout.layout("aaa bbb ccc", plain(width("aaa bbb") - 1));
  TEST_ASSERT_EQUAL_STRING("aaa|bbb|ccc", page_text(0).c_str());
}

void test_x_positions_follow_glyph_advances() {
  layout.layout("Wil!", plain(200));
  const GlyphSpan p = layout.page(0);
  TEST_ASSERT_EQUAL_INT(4, p.size);
  TEST_ASSERT_EQUAL_INT(0, p[0].x);
  TEST_ASSERT_EQUAL_INT(Font::advance('W'), p[1].x);
  TEST_ASSERT_EQUAL_INT(Font::advance('W') + Font::advance('i'), p[2].x);
  TEST_ASSERT_EQUAL_INT(width("Wil"), p[3].x);
}

void test_word_longer_than_line_is_hard_broken() {
  layout.layout("mmmmmmmmmm", plain(4 * Font::advance('m')));
  TEST_ASSERT_EQUAL_STRING("mmmm|mmmm|mm", page_text(0).c_str());

  // Prima va a capo, poi spezza.
  layout.layout("ab mmmmmmmmmm", plain(4 * Font::advance('m')));
  TEST_ASSERT_EQUAL_STRING("ab|mmmm|mmmm", page_text(0).c_str());
  TEST_ASSERT_EQUAL_STRING("mm", page_text(1).c_str());
}

void test_paginates_every_three_lines() {
  layout.layout("aaa bbb ccc ddd eee", plain(width("aaa")));
  TEST_ASSERT_EQUAL_INT(2, layout.page_count());
  TEST_ASSERT_EQUAL_STRING("aaa|bbb|ccc", page_text(0).c_str());
  TEST_ASSERT_EQUAL_STRING("ddd|eee", page_text(1).c_str());
  TEST_ASSERT_EQUAL_INT(3, layout.page_line_count(0));
  TEST_ASSERT_EQUAL_INT(2, layout.page_line_count(1));
  TEST_ASSERT_EQUAL_INT(9, layout.page_glyph_count(0));
  TEST_ASSERT_EQUAL_INT(6, layout.page_glyph_count(1));
  TEST_ASSERT_EQUAL_INT(0, layout.page(1)[0].line);
  TEST_ASSERT_EQUAL_INT(0, layout.page_glyph_count(2));
  TEST_ASSERT_FALSE(layout.overflow());
}

void test_asterisk_and_indented_wrapped_lines() {
  layout.layout("aaa bbb ccc", bulleted(indent() + width("aaa bbb")));
  TEST_ASSERT_EQUAL_STRING("* aaa bbb|ccc", page_text(0).c_str());
  const GlyphSpan p = layout.page(0);
  TEST_ASSERT_EQUAL_INT(0, p[0].x);
  TEST_ASSERT_EQUAL_INT(indent(), p[2].x);  // prima 'a'
  const auto* c = find('c');
  TEST_ASSERT_EQUAL_INT(1, c->line);
  TEST_ASSERT_EQUAL_INT(indent(), c->x);
}

void test_every_page_starts_with_asterisk() {
  layout.layout("aaa bbb ccc ddd", bulleted(indent() + width("aaa")));
  TEST_ASSERT_EQUAL_INT(2, layout.page_count());
  TEST_ASSERT_EQUAL_STRING("* aaa|bbb|ccc", page_text(0).c_str());
  TEST_ASSERT_EQUAL_STRING("* ddd", page_text(1).c_str());
}

void test_handwritten_asterisk_is_not_doubled() {
  layout.layout("* ciao", bulleted(200));
  TEST_ASSERT_EQUAL_STRING("* ciao", page_text(0).c_str());
}

void test_cat_name_substitution_changes_wrap() {
  const char* text = "Ciao {CAT_NAME}, come va?";
  const int max = indent() + width("Ciao Tom, come va?");

  layout.layout(text, bulleted(max, "Tom"));
  TEST_ASSERT_EQUAL_STRING("* Ciao Tom, come va?", page_text(0).c_str());

  layout.layout(text, bulleted(max, "WWWWWWWWWW"));
  TEST_ASSERT_EQUAL_STRING("* Ciao WWWWWWWWWW,|come va?", page_text(0).c_str());
  TEST_ASSERT_EQUAL_INT(indent(), find('c')->x);
}

void test_utf8_accents_and_heart() {
  layout.layout("àèéìòùÀÈÉÌÒÙÜü♡…’“”", plain(240));
  const uint16_t expected[] = {0xE0, 0xE8, 0xE9, 0xEC, 0xF2, 0xF9, 0xC0, 0xC8, 0xC9, 0xCC,
                               0xD2, 0xD9, 0xDC, 0xFC, 0x2661, 0x2026, 0x2019, 0x201C, 0x201D};
  const int n = sizeof(expected) / sizeof(expected[0]);
  const GlyphSpan p = layout.page(0);
  TEST_ASSERT_EQUAL_INT(n, p.size);
  for (int i = 0; i < n; ++i) TEST_ASSERT_EQUAL_HEX16(expected[i], p[i].cp);
}

void test_unknown_codepoints_become_question_mark() {
  // € (3 byte), emoji (4 byte), byte non valido, sequenza troncata prima di 'c'.
  layout.layout("a\xE2\x82\xAC" "b\xF0\x9F\x98\x80" "c\xFF" "d\xC3" "e", plain(240));
  TEST_ASSERT_EQUAL_STRING("a?b?c?d?e", page_text(0).c_str());
}

void test_explicit_pause_is_converted_to_ticks() {
  layout.layout("ab{p:400}cd", plain(240));
  TEST_ASSERT_EQUAL_STRING("abcd", page_text(0).c_str());
  TEST_ASSERT_EQUAL_UINT16(12, find('b')->pause_after);
  TEST_ASSERT_EQUAL_UINT16(0, find('a')->pause_after);

  layout.layout("{p:100}hi", plain(240));
  TEST_ASSERT_EQUAL_UINT16(3, layout.lead_pause());
}

void test_punctuation_pauses() {
  layout.layout("Si, no. Ah! Ok; va: eh? fine.", plain(240));
  TEST_ASSERT_EQUAL_UINT16(TextLayout::kShortPause, find(',')->pause_after);
  TEST_ASSERT_EQUAL_UINT16(TextLayout::kLongPause, find('.')->pause_after);
  TEST_ASSERT_EQUAL_UINT16(TextLayout::kLongPause, find('!')->pause_after);
  TEST_ASSERT_EQUAL_UINT16(TextLayout::kShortPause, find(';')->pause_after);
  TEST_ASSERT_EQUAL_UINT16(TextLayout::kShortPause, find(':')->pause_after);
  TEST_ASSERT_EQUAL_UINT16(TextLayout::kLongPause, find('?')->pause_after);
  TEST_ASSERT_EQUAL_UINT16(0, find('.', 1)->pause_after);  // fine del testo
  TEST_ASSERT_EQUAL_UINT16(0, find('S')->pause_after);

  // Gruppi di punteggiatura: la pausa va sull'ultimo carattere.
  layout.layout("Beh... ?! \"Ok.\" 3.14 sì\xE2\x80\xA6 no", plain(240));
  TEST_ASSERT_EQUAL_UINT16(0, find('.', 0)->pause_after);
  TEST_ASSERT_EQUAL_UINT16(0, find('.', 1)->pause_after);
  TEST_ASSERT_EQUAL_UINT16(TextLayout::kLongPause, find('.', 2)->pause_after);
  TEST_ASSERT_EQUAL_UINT16(0, find('?')->pause_after);
  TEST_ASSERT_EQUAL_UINT16(TextLayout::kLongPause, find('!')->pause_after);
  TEST_ASSERT_EQUAL_UINT16(0, find('.', 3)->pause_after);   // "Ok."
  TEST_ASSERT_EQUAL_UINT16(TextLayout::kLongPause, find('"', 1)->pause_after);
  TEST_ASSERT_EQUAL_UINT16(0, find('.', 4)->pause_after);   // 3.14
  TEST_ASSERT_EQUAL_UINT16(TextLayout::kLongPause, find(0x2026)->pause_after);

  // La pausa automatica si somma a {p:ms}.
  layout.layout("Ah.{p:400} Ok", plain(240));
  TEST_ASSERT_EQUAL_UINT16(TextLayout::kLongPause + 12, find('.')->pause_after);
}

void test_shake_only_inside_span() {
  layout.layout("ab{shake}cd{/shake}ef", plain(240));
  TEST_ASSERT_EQUAL_STRING("abcdef", page_text(0).c_str());
  const GlyphSpan p = layout.page(0);
  const bool expected[] = {false, false, true, true, false, false};
  for (int i = 0; i < 6; ++i) TEST_ASSERT_EQUAL(expected[i], p[i].shake);
}

void test_speed_lasts_until_newline() {
  layout.layout("a{s:2}bc\nd", plain(240));
  TEST_ASSERT_EQUAL_UINT8(0, find('a')->speed);
  TEST_ASSERT_EQUAL_UINT8(2, find('b')->speed);
  TEST_ASSERT_EQUAL_UINT8(2, find('c')->speed);
  TEST_ASSERT_EQUAL_UINT8(0, find('d')->speed);
}

void test_explicit_newline() {
  layout.layout("ab\ncd", plain(240));
  TEST_ASSERT_EQUAL_STRING("ab|cd", page_text(0).c_str());
  TEST_ASSERT_EQUAL_INT(0, find('c')->x);

  layout.layout("ab\\ncd", plain(240));  // "\n" scritto come due caratteri
  TEST_ASSERT_EQUAL_STRING("ab|cd", page_text(0).c_str());

  layout.layout("ab\ncd", bulleted(240));
  TEST_ASSERT_EQUAL_STRING("* ab|cd", page_text(0).c_str());
  TEST_ASSERT_EQUAL_INT(indent(), find('c')->x);

  layout.layout("ab\n* cd", bulleted(240));
  TEST_ASSERT_EQUAL_STRING("* ab|* cd", page_text(0).c_str());
  TEST_ASSERT_EQUAL_INT(0, find('*', 1)->x);

  layout.layout("a\n\nb\nc\nd", plain(240));  // riga vuota; la quarta riga va alla pagina dopo
  TEST_ASSERT_EQUAL_STRING("a||b", page_text(0).c_str());
  TEST_ASSERT_EQUAL_STRING("c|d", page_text(1).c_str());
}

void test_overflow_flag() {
  layout.layout("Una frase normale.", bulleted(178));
  TEST_ASSERT_FALSE(layout.overflow());

  std::string text;
  for (int i = 0; i < TextLayout::kMaxPages * TextLayout::kMaxLines + 1; ++i) text += "aaa ";
  layout.layout(text.c_str(), plain(width("aaa")));
  TEST_ASSERT_TRUE(layout.overflow());
  TEST_ASSERT_EQUAL_INT(TextLayout::kMaxPages, layout.page_count());

  std::string many(TextLayout::kMaxGlyphs + 10, 'i');
  layout.layout(many.c_str(), plain(240));
  TEST_ASSERT_TRUE(layout.overflow());
  TEST_ASSERT_TRUE(layout.glyph_count() <= TextLayout::kMaxGlyphs);

  std::string past_last_page(TextLayout::kMaxPages * TextLayout::kMaxLines, '\n');
  past_last_page += std::string(100, 'a');
  layout.layout(past_last_page.c_str(), plain(240));
  TEST_ASSERT_TRUE(layout.overflow());
  TEST_ASSERT_EQUAL_INT(0, layout.glyph_count());
}

void test_typical_line_fits_with_portrait() {
  layout.layout("Ciao! Non pensavo che venissi fin qui.", bulleted(178));
  TEST_ASSERT_EQUAL_INT(1, layout.page_line_count(0));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_wraps_at_word_boundaries);
  RUN_TEST(test_x_positions_follow_glyph_advances);
  RUN_TEST(test_word_longer_than_line_is_hard_broken);
  RUN_TEST(test_paginates_every_three_lines);
  RUN_TEST(test_asterisk_and_indented_wrapped_lines);
  RUN_TEST(test_every_page_starts_with_asterisk);
  RUN_TEST(test_handwritten_asterisk_is_not_doubled);
  RUN_TEST(test_cat_name_substitution_changes_wrap);
  RUN_TEST(test_utf8_accents_and_heart);
  RUN_TEST(test_unknown_codepoints_become_question_mark);
  RUN_TEST(test_explicit_pause_is_converted_to_ticks);
  RUN_TEST(test_punctuation_pauses);
  RUN_TEST(test_shake_only_inside_span);
  RUN_TEST(test_speed_lasts_until_newline);
  RUN_TEST(test_explicit_newline);
  RUN_TEST(test_overflow_flag);
  RUN_TEST(test_typical_line_fits_with_portrait);
  return UNITY_END();
}
