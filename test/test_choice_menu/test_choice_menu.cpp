#include <unity.h>

#include "../support/frame_harness.h"
#include "engine/choice_menu.h"
#include "engine/dialog_box.h"
#include "engine/font.h"
#include "platform/fake/fake_control.h"

using harness::Frame;

namespace {

namespace fake = platform::fake;
engine::Input input;

void press(engine::ChoiceMenu& menu, platform::Button button) {
  fake::set_buttons(button);
  for (int ms = 0; ms < 15; ++ms) {
    fake::advance_millis(1);
    input.poll(platform::millis());
  }
  fake::set_buttons(0);
  for (int ms = 0; ms < 15; ++ms) {
    fake::advance_millis(1);
    input.poll(platform::millis());
  }
  input.update();
  menu.update(input);
}

Frame render(const engine::ChoiceMenu& menu) {
  return harness::capture([&](engine::Canvas& canvas) { menu.draw(canvas); });
}

int glyph_pixels(const char* text) {
  LGFX_Sprite band;
  band.setColorDepth(16);
  band.createSprite(engine::Canvas::kWidth, 32);
  engine::Canvas canvas(band, 0);
  canvas.fill(TFT_BLACK);
  engine::Font::draw_text(canvas, 0, 4, text, TFT_WHITE, engine::DialogBox::kTextScale);
  int count = 0;
  for (int y = 0; y < 32; ++y) {
    for (int x = 0; x < engine::Canvas::kWidth; ++x) count += canvas.row(y)[x] == 0xFFFF;
  }
  return count;
}

void assert_complete_second_label(const engine::ChoiceMenu& menu, const char* text, bool on_top) {
  const Frame frame = render(menu);
  const int left = engine::DialogBox::kX;
  const int top = on_top ? engine::DialogBox::kTopY : engine::DialogBox::kBottomY;
  const int right = left + engine::DialogBox::kWidth;
  const int bottom = top + engine::DialogBox::kHeight;
  int white = 0;
  for (int y = 0; y < engine::Canvas::kHeight; ++y) {
    for (int x = 0; x < engine::Canvas::kWidth; ++x) {
      const uint16_t pixel = frame[y * engine::Canvas::kWidth + x];
      if (x < left || x >= right || y < top || y >= bottom) TEST_ASSERT_EQUAL_HEX16(0, pixel);
      if (x >= left + 4 && x < right - 4 && y >= top + 4 && y < bottom - 4) white += pixel == 0xFFFF;
    }
  }
  TEST_ASSERT_EQUAL(glyph_pixels(text), white);
}

void assert_vertical_navigation(engine::ChoiceMenu& menu) {
  press(menu, platform::BTN_RIGHT);
  TEST_ASSERT_EQUAL(0, menu.selected());
  press(menu, platform::BTN_DOWN);
  TEST_ASSERT_EQUAL(1, menu.selected());
  press(menu, platform::BTN_LEFT);
  TEST_ASSERT_EQUAL(1, menu.selected());
  press(menu, platform::BTN_UP);
  TEST_ASSERT_EQUAL(0, menu.selected());
}

uint16_t rgb(uint16_t pixel) { return static_cast<uint16_t>((pixel >> 8) | (pixel << 8)); }

// Una cornice a tema non lascia bianco sul bordo, i motivi ci sono e non toccano righe,
// cuore o frecce: intorno a ogni pixel del menu semplice niente colore del motivo.
void assert_framed(engine::ChoiceMenu& menu, const engine::DialogBox::FrameStyle& style, bool on_top, const char* name) {
  using engine::DialogBox;
  const int top = DialogBox::box_y(on_top);
  const Frame framed = render(menu);
  for (int height : {32, 64}) {
    const Frame bands = harness::capture([&](engine::Canvas& canvas) { menu.draw(canvas); }, height);
    TEST_ASSERT_EQUAL_UINT16_ARRAY_MESSAGE(framed.data(), bands.data(), framed.size(), name);
  }
  int motif = 0;
  for (int y = top; y < top + DialogBox::kHeight; ++y) {
    for (int x = DialogBox::kX; x < DialogBox::kX + DialogBox::kWidth; ++x) {
      const uint16_t c = rgb(framed[y * 480 + x]);
      const bool ring = x < DialogBox::kX + 4 || x >= DialogBox::kX + DialogBox::kWidth - 4 || y < top + 4 ||
                        y >= top + DialogBox::kHeight - 4;
      if (ring) TEST_ASSERT_NOT_EQUAL_MESSAGE(0xFFFF, c, name);
      if (y < top + DialogBox::kMaxMotifH && (c == style.color || (style.accent && c == style.accent))) ++motif;
    }
  }
  TEST_ASSERT_GREATER_THAN_MESSAGE(20, motif, name);
}

// Righe, cuore e frecce (bianco, giallo, rosso) senza colore del motivo intorno; le righe identiche
// a quelle del menu semplice. Le frecce no: con un motivo a destra scendono sotto di lui.
void assert_text_clear_of_motifs(const Frame& plain, const Frame& framed, const engine::DialogBox::FrameStyle& style,
                                 bool on_top, const char* name) {
  using engine::DialogBox;
  const int top = DialogBox::box_y(on_top);
  const int arrows = DialogBox::kX + DialogBox::kWidth - 40;
  for (int y = top + 4; y < top + DialogBox::kHeight - 4; ++y) {
    for (int x = DialogBox::kX + 4; x < DialogBox::kX + DialogBox::kWidth - 4; ++x) {
      if (x < arrows && plain[y * 480 + x]) TEST_ASSERT_EQUAL_HEX16_MESSAGE(plain[y * 480 + x], framed[y * 480 + x], name);
      const uint16_t ink = rgb(framed[y * 480 + x]);
      if (ink != 0xFFFF && ink != 0xFFE0 && ink != 0xF800) continue;
      for (int dy = -2; dy <= 2; ++dy) {
        for (int dx = -2; dx <= 2; ++dx) {
          const uint16_t c = rgb(framed[(y + dy) * 480 + x + dx]);
          if (c == style.color || (style.accent && c == style.accent)) {
            char message[96];
            std::snprintf(message, sizeof(message), "%s: motivo vicino al testo in (%d, %d)", name, x, y - top);
            TEST_FAIL_MESSAGE(message);
          }
        }
      }
    }
  }
}

}  // namespace

void setUp() {
  input = engine::Input();
  fake::set_buttons(0);
  fake::set_touch(false);
  fake::set_millis(1000);
}
void tearDown() {}

void test_two_short_choices_remain_horizontal() {
  const char* texts[] = {"SÌ", "NON ORA"};
  engine::ChoiceMenu menu;
  menu.open(texts, 2, false);
  assert_complete_second_label(menu, texts[1], false);
  press(menu, platform::BTN_DOWN);
  TEST_ASSERT_EQUAL(0, menu.selected());
  press(menu, platform::BTN_RIGHT);
  TEST_ASSERT_EQUAL(1, menu.selected());
  press(menu, platform::BTN_UP);
  TEST_ASSERT_EQUAL(1, menu.selected());
  press(menu, platform::BTN_LEFT);
  TEST_ASSERT_EQUAL(0, menu.selected());
  press(menu, platform::BTN_A);
  TEST_ASSERT_FALSE(menu.is_open());
}

void test_long_second_choice_is_complete_inside_both_dialog_positions() {
  const char* texts[] = {"LA PIOGGIA", "IL DISEGNO DEL GATTO"};
  for (bool on_top : {false, true}) {
    engine::ChoiceMenu menu;
    menu.open(texts, 2, on_top);
    assert_complete_second_label(menu, texts[1], on_top);
  }
}

void test_a_long_label_in_either_column_uses_vertical_navigation() {
  const char* texts[] = {"SÌ", "IL DISEGNO DEL GATTO"};
  for (int i = 0; i < 2; ++i) {
    engine::ChoiceMenu menu;
    menu.open(texts, 2, true);
    assert_vertical_navigation(menu);
    const char* swap = texts[0];
    texts[0] = texts[1];
    texts[1] = swap;
  }
}

void test_label_at_column_width_stays_horizontal() {
  const char* texts[] = {"SÌ", "AAAAAAAAAAAAAAI"};
  TEST_ASSERT_EQUAL(176, engine::Font::text_width(texts[1]) * engine::DialogBox::kTextScale);
  engine::ChoiceMenu menu;
  menu.open(texts, 2, true);
  assert_complete_second_label(menu, texts[1], true);
  press(menu, platform::BTN_RIGHT);
  TEST_ASSERT_EQUAL(1, menu.selected());
}

void test_label_just_over_column_width_uses_vertical_navigation() {
  const char* texts[] = {"SÌ", "AAAAAAAAAAAAAAI!"};
  TEST_ASSERT_EQUAL(180, engine::Font::text_width(texts[1]) * engine::DialogBox::kTextScale);
  engine::ChoiceMenu menu;
  menu.open(texts, 2, true);
  assert_complete_second_label(menu, texts[1], true);
  assert_vertical_navigation(menu);
}

void test_accented_utf8_width_is_measured_in_glyphs() {
  const char* texts[] = {"SÌ", "ÈÈÈÈÈÈÈÈÈÈÈÈÈÈÈÈ"};
  TEST_ASSERT_EQUAL(160, engine::Font::text_width(texts[1]) * engine::DialogBox::kTextScale);
  engine::ChoiceMenu menu;
  menu.open(texts, 2, false);
  assert_complete_second_label(menu, texts[1], false);
  press(menu, platform::BTN_RIGHT);
  TEST_ASSERT_EQUAL(1, menu.selected());
}

void test_accented_utf8_over_column_width_uses_vertical_navigation() {
  const char* texts[] = {"SÌ", "ÈÈÈÈÈÈÈÈÈÈÈÈÈÈÈÈÈÈ"};
  TEST_ASSERT_EQUAL(180, engine::Font::text_width(texts[1]) * engine::DialogBox::kTextScale);
  engine::ChoiceMenu menu;
  menu.open(texts, 2, false);
  assert_complete_second_label(menu, texts[1], false);
  assert_vertical_navigation(menu);
}

void test_three_and_four_choices_remain_vertical() {
  const char* texts[] = {"A", "B", "C", "D"};
  for (int count : {3, 4}) {
    engine::ChoiceMenu menu;
    menu.open(texts, count, false);
    assert_vertical_navigation(menu);
  }
}

// Se un'etichetta non entra in una colonna, il riquadro mostra quattro righe e scorre con il cursore.
void test_long_lists_scroll_with_the_cursor() {
  const char* texts[] = {"1", "2", "3", "4", "5", "LASCIA STARE PER ORA"};
  engine::ChoiceMenu menu;
  menu.open(texts, 6, false);
  const Frame top = render(menu);
  for (int i = 0; i < 3; ++i) press(menu, platform::BTN_DOWN);
  TEST_ASSERT_EQUAL(3, menu.selected());
  TEST_ASSERT_EQUAL(0, menu.first_visible());
  press(menu, platform::BTN_DOWN);
  TEST_ASSERT_EQUAL(4, menu.selected());
  TEST_ASSERT_EQUAL(1, menu.first_visible());
  for (int i = 0; i < 4; ++i) press(menu, platform::BTN_DOWN);
  TEST_ASSERT_EQUAL(5, menu.selected());
  TEST_ASSERT_EQUAL(2, menu.first_visible());
  const Frame bottom = render(menu);
  TEST_ASSERT_FALSE(top == bottom);
  for (int i = 0; i < 4; ++i) press(menu, platform::BTN_UP);
  TEST_ASSERT_EQUAL(1, menu.selected());
  TEST_ASSERT_EQUAL(1, menu.first_visible());
  press(menu, platform::BTN_UP);
  TEST_ASSERT_EQUAL(0, menu.first_visible());
  TEST_ASSERT_TRUE(top == render(menu));
  press(menu, platform::BTN_A);
  TEST_ASSERT_FALSE(menu.is_open());
  TEST_ASSERT_EQUAL(0, menu.selected());
}

// Le frecce compaiono solo dal lato in cui ci sono altre opzioni.
void test_scroll_arrows_show_only_where_more_options_wait() {
  const char* texts[] = {"1", "2", "3", "4", "CINQUE O ANCHE SEI"};
  const int x0 = engine::DialogBox::kX + engine::DialogBox::kWidth - 40;
  const int top = engine::DialogBox::kBottomY;
  auto white_in = [&](const Frame& f, int y0, int y1) {
    int n = 0;
    for (int y = top + y0; y < top + y1; ++y) {
      for (int x = x0; x < x0 + 24; ++x) n += f[y * engine::Canvas::kWidth + x] == 0xFFFF;
    }
    return n;
  };
  engine::ChoiceMenu menu;
  menu.open(texts, 5, false);
  Frame f = render(menu);
  TEST_ASSERT_EQUAL(0, white_in(f, 8, 20));
  TEST_ASSERT_GREATER_THAN(0, white_in(f, 80, 92));
  for (int i = 0; i < 4; ++i) press(menu, platform::BTN_DOWN);
  f = render(menu);
  TEST_ASSERT_GREATER_THAN(0, white_in(f, 8, 20));
  TEST_ASSERT_EQUAL(0, white_in(f, 80, 92));

  const char* four[] = {"1", "2", "3", "4"};
  menu.open(four, 4, false);
  f = render(menu);
  TEST_ASSERT_EQUAL(0, white_in(f, 8, 20));
  TEST_ASSERT_EQUAL(0, white_in(f, 80, 92));
}

// Ogni disposizione del menu con cornici diverse: il gatto, il narratore, uno stile grande quanto il massimo.
void test_framed_menus_keep_text_cursor_and_arrows_clear_of_motifs() {
  using engine::DialogBox;
  static constexpr const char* kBig[] = {"####################", "#++++++++++++++++++#", "#++++++++++++++++++#",
                                         "#++++++++++++++++++#", "#++++++++++++++++++#", "#++++++++++++++++++#",
                                         "#++++++++++++++++++#", "####################"};
  static constexpr DialogBox::FrameStyle kBigStyle = {kBig, 20, 8, 2, 0x07E0, 0x001F, DialogBox::Border::Riveted, 3};
  static_assert(DialogBox::fits(kBigStyle));
  struct Look {
    DialogBox::Frame frame;
    const DialogBox::FrameStyle* style;
  };
  const Look looks[] = {{DialogBox::Frame::Cat, nullptr}, {DialogBox::Frame::Narrator, nullptr},
                        {DialogBox::Frame::Plain, &kBigStyle}};
  const char* two[] = {"SÌ", "NON ORA"};
  const char* three[] = {"RIPRENDI", "OGGETTI", "AUDIO: ATTIVO"};
  const char* four[] = {"TOMMI", "BIA", "NAYRU", "IL GATTO"};
  const char* seven[] = {"PARLA", "BIA", "MEMORIE", "TORNA NEL GIOCO", "AUDIO", "RIGIOCA", "CHIUDI"};
  const char* eight[] = {"PARLA", "BIA", "MEMORIE", "TORNA NEL GIOCO", "AUDIO", "DISEGNI", "RIGIOCA", "DEEP SLEEP"};
  const char* five[] = {"RIPRENDI", "OGGETTI", "AUDIO: ATTIVO", "DEEP SLEEP", "DISEGNI"};
  const char* scrolling[] = {"1", "2", "3", "4", "5", "LASCIA STARE PER ORA"};
  const char* wide[] = {"A", "B", "C", "UNA RISPOSTA LUNGHISSIMA CHE ARRIVA"};
  struct Case {
    const char* const* texts;
    int count;
    int downs;
  };
  const Case cases[] = {{two, 2, 0},   {three, 3, 0},     {four, 4, 0},     {five, 5, 3},
                        {seven, 7, 0}, {seven, 7, 6},     {eight, 8, 0},    {eight, 8, 7},
                        {wide, 4, 3},  {scrolling, 6, 0}, {scrolling, 6, 5}};
  for (const Look& look : looks) {
    const DialogBox::FrameStyle style = look.style ? *look.style : DialogBox::frame_style(look.frame);
    for (bool on_top : {false, true}) {
      for (const Case& c : cases) {
        engine::ChoiceMenu framed, plain;
        framed.open(c.texts, c.count, on_top, look.frame, look.style);
        plain.open(c.texts, c.count, on_top);
        for (int i = 0; i < c.downs; ++i) {
          press(framed, platform::BTN_DOWN);
          press(plain, platform::BTN_DOWN);
        }
        char name[64];
        std::snprintf(name, sizeof(name), "%s %d opzioni, giù %d, %s", look.style ? "grande" : "cornice", c.count,
                      c.downs, on_top ? "sopra" : "sotto");
        if (c.texts != wide) assert_framed(framed, style, on_top, name);
        assert_text_clear_of_motifs(render(plain), render(framed), style, on_top, name);
      }
    }
  }
}

// Le frecce si spostano sotto il motivo di destra, ma restano dal lato giusto.
void test_framed_scroll_arrows_follow_the_options() {
  const char* texts[] = {"1", "2", "3", "4", "CINQUE O ANCHE SEI"};
  engine::ChoiceMenu menu;
  menu.open(texts, 5, false, engine::DialogBox::Frame::Cat);
  const int top = engine::DialogBox::kBottomY;
  auto white_in = [&](const Frame& f, int y0, int y1) {
    int n = 0;
    for (int y = top + y0; y < top + y1; ++y) {
      for (int x = engine::DialogBox::kX + 300; x < engine::DialogBox::kX + engine::DialogBox::kWidth; ++x) {
        n += f[y * engine::Canvas::kWidth + x] == 0xFFFF;
      }
    }
    return n;
  };
  Frame f = render(menu);
  TEST_ASSERT_EQUAL(0, white_in(f, 0, 50));
  TEST_ASSERT_GREATER_THAN(0, white_in(f, 50, 100));
  for (int i = 0; i < 4; ++i) press(menu, platform::BTN_DOWN);
  f = render(menu);
  TEST_ASSERT_GREATER_THAN(0, white_in(f, 0, 50));
  TEST_ASSERT_EQUAL(0, white_in(f, 50, 100));
  harness::snapshot(f, "choice_menu_cat_scrolled");
}

// Da cinque a otto opzioni corte: due colonne lette dall'alto in basso, tutte visibili insieme.
void test_five_to_eight_short_choices_fill_two_columns() {
  const char* texts[] = {"PARLA", "BIA", "MEMORIE", "TORNA NEL GIOCO", "AUDIO", "DISEGNI", "RIGIOCA", "DEEP SLEEP"};
  engine::ChoiceMenu menu;
  menu.open(texts, 8, false, engine::DialogBox::Frame::Cat);
  const Frame f = render(menu);
  harness::snapshot(f, "choice_menu_two_columns");
  const int top = engine::DialogBox::kBottomY;
  const int middle = engine::DialogBox::kX + engine::DialogBox::kWidth / 2;
  int left = 0, right = 0;
  for (int y = top + 4; y < top + engine::DialogBox::kHeight - 4; ++y) {
    for (int x = engine::DialogBox::kX + 4; x < engine::DialogBox::kX + engine::DialogBox::kWidth - 4; ++x) {
      const bool white = f[y * engine::Canvas::kWidth + x] == 0xFFFF;
      (x < middle ? left : right) += white;
    }
  }
  TEST_ASSERT_EQUAL(glyph_pixels("BIA") + glyph_pixels("MEMORIE") + glyph_pixels("TORNA NEL GIOCO"), left);
  TEST_ASSERT_EQUAL(glyph_pixels("AUDIO") + glyph_pixels("DISEGNI") + glyph_pixels("RIGIOCA") +
                        glyph_pixels("DEEP SLEEP"),
                    right);

  for (int i = 1; i < 8; ++i) {
    press(menu, platform::BTN_DOWN);
    TEST_ASSERT_EQUAL(i, menu.selected());
  }
  press(menu, platform::BTN_DOWN);
  TEST_ASSERT_EQUAL(7, menu.selected());
  press(menu, platform::BTN_LEFT);
  TEST_ASSERT_EQUAL(3, menu.selected());
  press(menu, platform::BTN_LEFT);
  TEST_ASSERT_EQUAL(3, menu.selected());
  press(menu, platform::BTN_UP);
  TEST_ASSERT_EQUAL(2, menu.selected());
  press(menu, platform::BTN_RIGHT);
  TEST_ASSERT_EQUAL(6, menu.selected());
  press(menu, platform::BTN_RIGHT);
  TEST_ASSERT_EQUAL(6, menu.selected());
  TEST_ASSERT_EQUAL(0, menu.first_visible());

  // Con un numero dispari la colonna destra è più corta: dall'ultima riga a sinistra si va in fondo a destra.
  menu.open(texts, 5, false);
  press(menu, platform::BTN_DOWN);
  press(menu, platform::BTN_DOWN);
  press(menu, platform::BTN_RIGHT);
  TEST_ASSERT_EQUAL(4, menu.selected());
  press(menu, platform::BTN_A);
  TEST_ASSERT_FALSE(menu.is_open());
  TEST_ASSERT_EQUAL(4, menu.selected());
}

void click(engine::ChoiceMenu& menu, int x, int y);

void test_touch_picks_either_column() {
  const char* texts[] = {"UNO", "DUE", "TRE", "QUATTRO", "CINQUE"};
  const int line = engine::Font::line_height() * engine::DialogBox::kTextScale;
  const int start = engine::DialogBox::kBottomY + 8 + (line + 2) / 2;
  engine::ChoiceMenu menu;
  menu.open(texts, 5, false);
  click(menu, 340, start + 2 * (line + 2) + 3);  // sotto CINQUE non c'è niente
  TEST_ASSERT_TRUE(menu.is_open());
  click(menu, 340, start + (line + 2) + 3);
  TEST_ASSERT_FALSE(menu.is_open());
  TEST_ASSERT_EQUAL(4, menu.selected());
  menu.open(texts, 5, false);
  click(menu, 100, start + 2 * (line + 2) + 3);
  TEST_ASSERT_FALSE(menu.is_open());
  TEST_ASSERT_EQUAL(2, menu.selected());
}

void click(engine::ChoiceMenu& menu, int x, int y) {
  fake::set_touch(true, x, y);
  for (int i = 0; i < 20; ++i) { fake::advance_millis(1); input.poll(platform::millis()); }
  fake::set_touch(false);
  for (int i = 0; i < 90; ++i) { fake::advance_millis(1); input.poll(platform::millis()); }
  input.update();
  menu.update(input);
}

void test_touch_selects_choices_and_scrolls_without_confirming() {
  engine::ChoiceMenu menu;
  const char* two[] = {"NO", "SI"};
  menu.open(two, 2, false);
  click(menu, 300, 258);
  TEST_ASSERT_FALSE(menu.is_open());
  TEST_ASSERT_EQUAL(1, menu.selected());
  const char* many[] = {"UNO", "DUE", "TRE", "QUATTRO", "CINQUE", "SEI, MA ANCHE DI PIÙ"};
  menu.open(many, 6, true);
  click(menu, 440, 92);
  TEST_ASSERT_TRUE(menu.is_open());
  TEST_ASSERT_EQUAL(1, menu.first_visible());
  click(menu, 440, 92);
  TEST_ASSERT_TRUE(menu.is_open());
  TEST_ASSERT_EQUAL(2, menu.first_visible());
  const int line = engine::Font::line_height() * engine::DialogBox::kTextScale;
  click(menu, 100, engine::DialogBox::kTopY + 8 + 3 * (line + 2) + 3);
  TEST_ASSERT_FALSE(menu.is_open());
  TEST_ASSERT_EQUAL(5, menu.selected());
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_touch_selects_choices_and_scrolls_without_confirming);
  RUN_TEST(test_two_short_choices_remain_horizontal);
  RUN_TEST(test_long_second_choice_is_complete_inside_both_dialog_positions);
  RUN_TEST(test_a_long_label_in_either_column_uses_vertical_navigation);
  RUN_TEST(test_label_at_column_width_stays_horizontal);
  RUN_TEST(test_label_just_over_column_width_uses_vertical_navigation);
  RUN_TEST(test_accented_utf8_width_is_measured_in_glyphs);
  RUN_TEST(test_accented_utf8_over_column_width_uses_vertical_navigation);
  RUN_TEST(test_three_and_four_choices_remain_vertical);
  RUN_TEST(test_long_lists_scroll_with_the_cursor);
  RUN_TEST(test_five_to_eight_short_choices_fill_two_columns);
  RUN_TEST(test_touch_picks_either_column);
  RUN_TEST(test_scroll_arrows_show_only_where_more_options_wait);
  RUN_TEST(test_framed_menus_keep_text_cursor_and_arrows_clear_of_motifs);
  RUN_TEST(test_framed_scroll_arrows_follow_the_options);
  return UNITY_END();
}
