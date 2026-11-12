#include <unity.h>

#include "engine/dialog_box.h"
#include "../support/frame_harness.h"
#include "../support/frame_style_check.h"
#include "platform/fake/fake_control.h"

namespace fake = platform::fake;

namespace {

engine::Input input;
uint32_t now = 0;

// Un tick di gioco con i tasti indicati premuti per tutto il tick.
void tick(engine::DialogBox& box, uint8_t buttons = 0) {
  fake::set_buttons(buttons);
  for (int ms = 0; ms < 33; ++ms) input.poll(++now);
  fake::set_buttons(0);
  for (int ms = 0; ms < 10; ++ms) input.poll(++now);
  input.update();
  box.update(input);
}

engine::DialogBox::Line line(const char* text) {
  engine::DialogBox::Line l;
  l.text = text;
  l.asterisk = false;
  return l;
}

}  // namespace

void setUp() { input = engine::Input(); }
void tearDown() {}

void test_letters_appear_one_per_tick_at_speed_one() {
  engine::DialogBox box;
  box.open(line("abc"));
  tick(box);
  TEST_ASSERT_EQUAL_UINT32('a', box.letter_this_tick());
  tick(box);
  TEST_ASSERT_EQUAL_UINT32('b', box.letter_this_tick());
  TEST_ASSERT_FALSE(box.page_complete());
  tick(box);
  TEST_ASSERT_TRUE(box.page_complete());
}

void test_b_completes_page_and_a_closes() {
  engine::DialogBox box;
  box.open(line("una frase abbastanza lunga"));
  tick(box);
  tick(box, platform::BTN_B);
  TEST_ASSERT_TRUE(box.page_complete());
  TEST_ASSERT_TRUE(box.is_open());
  tick(box, platform::BTN_A);
  TEST_ASSERT_FALSE(box.is_open());
}

void test_a_does_not_skip_while_typing() {
  engine::DialogBox box;
  box.open(line("abcdef"));
  tick(box, platform::BTN_A);
  TEST_ASSERT_FALSE(box.page_complete());
  TEST_ASSERT_TRUE(box.is_open());
}

void test_explicit_pause_holds_next_letter() {
  engine::DialogBox box;
  box.open(line("a{p:100}b"));  // 100 ms = 3 tick
  tick(box);
  TEST_ASSERT_EQUAL_UINT32('a', box.letter_this_tick());
  for (int i = 0; i < 3; ++i) {
    tick(box);
    TEST_ASSERT_EQUAL_UINT32(0, box.letter_this_tick());
  }
  tick(box);
  TEST_ASSERT_EQUAL_UINT32('b', box.letter_this_tick());
}

void test_a_advances_through_pages() {
  engine::DialogBox box;
  box.open(line("uno\ndue\ntre\nquattro"));
  tick(box, platform::BTN_B);
  tick(box, platform::BTN_A);
  TEST_ASSERT_TRUE(box.is_open());
  TEST_ASSERT_FALSE(box.page_complete());
  tick(box, platform::BTN_B);
  tick(box, platform::BTN_A);
  TEST_ASSERT_FALSE(box.is_open());
}

void test_empty_text_closes_with_a() {
  engine::DialogBox box;
  box.open(line(""));
  TEST_ASSERT_TRUE(box.page_complete());
  tick(box, platform::BTN_A);
  TEST_ASSERT_FALSE(box.is_open());
}

void test_decorated_frames_preserve_text_and_render_identically_in_bands() {
  using Frame = engine::DialogBox::Frame;
  const Frame styles[] = {Frame::Plain, Frame::Cat, Frame::CatEgg, Frame::Kiss, Frame::Rain, Frame::Mana,
                          Frame::Bia, Frame::Librarian, Frame::Clockkeeper, Frame::Observer, Frame::System,
                          Frame::Narrator};
  engine::DialogBox box;
  auto speech = line("Il testo resta leggibile.\nAnche sulla seconda riga.");
  speech.portrait = gen::img::find("portraits/bia_neutral");
  TEST_ASSERT_NOT_NULL(speech.portrait);
  box.open(speech);
  tick(box, platform::BTN_B);
  const auto plain = harness::capture([&](engine::Canvas& canvas) { box.draw(canvas); });
  for (bool on_top : {false, true}) {
    box.set_on_top(on_top);
    const int top = engine::DialogBox::box_y(on_top);
    for (Frame style : styles) {
      speech.frame = style;
      box.open(speech);
      tick(box, platform::BTN_B);
      const auto full = harness::capture([&](engine::Canvas& canvas) { box.draw(canvas); }, 320);
      for (int height : {32, 64}) {
        const auto bands = harness::capture([&](engine::Canvas& canvas) { box.draw(canvas); }, height);
        TEST_ASSERT_EQUAL_UINT16_ARRAY(full.data(), bands.data(), full.size());
      }
      // I motivi restano sul perimetro: testo e ritratto occupano gli stessi pixel.
      for (int y = 18; y < engine::DialogBox::kHeight - 24; ++y) {
        for (int x = 8; x < engine::DialogBox::kWidth - 8; ++x) {
          TEST_ASSERT_EQUAL_HEX16(plain[(engine::DialogBox::kBottomY + y) * 480 + engine::DialogBox::kX + x],
                                  full[(top + y) * 480 + engine::DialogBox::kX + x]);
        }
      }
      for (int y = 0; y < 320; ++y) {
        for (int x = 0; x < 480; ++x) {
          if (y >= top && y < top + engine::DialogBox::kHeight && x >= engine::DialogBox::kX &&
              x < engine::DialogBox::kX + engine::DialogBox::kWidth) continue;
          TEST_ASSERT_EQUAL_HEX16(0, full[y * 480 + x]);
        }
      }
    }
  }
  speech.frame = Frame::Plain;
  box.set_on_top(false);
  box.open(speech);
  tick(box, platform::BTN_B);
  const auto reset = harness::capture([&](engine::Canvas& canvas) { box.draw(canvas); });
  // L'indicatore di avanzamento lampeggia: confronta il bordo, che deve tornare neutro.
  for (int y = 0; y < 8; ++y) {
    TEST_ASSERT_EQUAL_UINT16_ARRAY(plain.data() + (engine::DialogBox::kBottomY + y) * 480,
                                  reset.data() + (engine::DialogBox::kBottomY + y) * 480, 480);
  }
}

void test_easter_egg_frame_animation_is_identical_in_full_frame_and_bands() {
  for (bool on_top : {false, true}) {
    for (uint32_t tick : {0u, 22u, 45u, 67u, 90u, 135u}) {
      const auto draw = [&](engine::Canvas& canvas) {
        engine::DialogBox::draw_frame(canvas, engine::DialogBox::box_y(on_top), engine::DialogBox::Frame::CatEgg, tick);
      };
      const auto full = harness::capture(draw, 320);
      for (int height : {32, 64}) {
        const auto bands = harness::capture(draw, height);
        TEST_ASSERT_EQUAL_UINT16_ARRAY(full.data(), bands.data(), full.size());
      }
    }
  }
}

// Ogni bordo con un motivo grande quanto il massimo, pieno, accento compreso, anche al centro.
void test_frame_styles_stay_on_the_perimeter_with_every_border() {
  using engine::DialogBox;
  using Border = DialogBox::Border;
  static constexpr const char* kWide[] = {"#+#+#+#+#+#+#+#+#+#+", "+#+#+#+#+#+#+#+#+#+#", "#+#+#+#+#+#+#+#+#+#+",
                                          "+#+#+#+#+#+#+#+#+#+#", "#+#+#+#+#+#+#+#+#+#+", "+#+#+#+#+#+#+#+#+#+#",
                                          "#+#+#+#+#+#+#+#+#+#+", "+#+#+#+#+#+#+#+#+#+#"};
  static_assert(DialogBox::fits({kWide, 20, 8, 2, 0xFFFF, 0xF800, Border::Double, 3}));
  static_assert(!DialogBox::fits({kWide, 20, 8, 3, 0xFFFF, 0xF800, Border::Double, 3}), "troppo grande");
  static_assert(!DialogBox::fits({kWide, 21, 8, 1, 0xFFFF, 0xF800, Border::Double, 3}), "righe corte");
  static_assert(!DialogBox::fits({kWide, 20, 8, 2, 0xFFFF, 0xF800, Border::Double, 4}), "solo 2 o 3");
  const Border borders[] = {Border::Jagged, Border::Stepped, Border::Dashed, Border::Double,
                            Border::Riveted, Border::Wavy, Border::Scroll};
  for (Border border : borders) {
    for (uint16_t accent : {uint16_t{0}, uint16_t{0xF800}}) {
      const DialogBox::FrameStyle style = {kWide, 20, 8, 2, 0xFFFF, accent, border, 3};
      char name[32];
      std::snprintf(name, sizeof(name), "bordo %d accento %04X", static_cast<int>(border), accent);
      harness::check_frame_style(style, name);
      if (accent) {
        std::snprintf(name, sizeof(name), "border_%d", static_cast<int>(border));
        harness::snapshot(harness::capture([&](engine::Canvas& canvas) { DialogBox::draw_frame(canvas, 12, style); }),
                          name);
      }
    }
  }
}

// Le cornici dei personaggi e del narratore passano lo stesso controllo degli stili degli oggetti.
void test_every_character_frame_stays_on_the_perimeter() {
  using engine::DialogBox;
  using Frame = DialogBox::Frame;
  const Frame frames[] = {Frame::Cat, Frame::Kiss, Frame::Rain, Frame::Mana, Frame::Bia, Frame::Librarian,
                          Frame::Clockkeeper, Frame::Observer, Frame::System, Frame::Narrator};
  for (Frame frame : frames) {
    char name[32];
    std::snprintf(name, sizeof(name), "cornice %d", static_cast<int>(frame));
    harness::check_frame_style(DialogBox::frame_style(frame), name);
  }
  // Il narratore non somiglia a nessun personaggio e non è bianco.
  const DialogBox::FrameStyle narrator = DialogBox::frame_style(Frame::Narrator);
  TEST_ASSERT_NOT_EQUAL_HEX16(0xFFFF, narrator.color);
  for (Frame frame : frames) {
    if (frame == Frame::Narrator) continue;
    const DialogBox::FrameStyle other = DialogBox::frame_style(frame);
    TEST_ASSERT_FALSE(other.rows == narrator.rows || other.color == narrator.color);
  }
  harness::snapshot(harness::capture([&](engine::Canvas& canvas) { DialogBox::draw_frame(canvas, 12, narrator); }),
                    "frame_narrator");
}

void test_style_overrides_frame_until_the_next_line() {
  using engine::DialogBox;
  static constexpr const char* kDot[] = {"#"};
  static constexpr DialogBox::FrameStyle style = {kDot, 1, 1, 2, 0x07E0, 0, DialogBox::Border::Wavy, 2};
  DialogBox box;
  auto speech = line("ciao");
  speech.frame = DialogBox::Frame::Cat;
  speech.style = &style;
  box.open(speech);
  const auto styled = harness::capture([&](engine::Canvas& canvas) { box.draw(canvas); });
  const auto expected = harness::capture([&](engine::Canvas& canvas) {
    DialogBox::draw_frame(canvas, DialogBox::box_y(false), style);
  });
  for (int y = 0; y < 8; ++y) {
    TEST_ASSERT_EQUAL_UINT16_ARRAY(expected.data() + (DialogBox::kBottomY + y) * 480,
                                   styled.data() + (DialogBox::kBottomY + y) * 480, 480);
  }
  speech.style = nullptr;
  box.open(speech);
  TEST_ASSERT_NULL(box.style());
  TEST_ASSERT_EQUAL(static_cast<int>(DialogBox::Frame::Cat), static_cast<int>(box.frame()));
  speech.style = &style;
  box.open(speech);
  box.set_frame(DialogBox::Frame::CatEgg);
  TEST_ASSERT_NULL(box.style());
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_letters_appear_one_per_tick_at_speed_one);
  RUN_TEST(test_b_completes_page_and_a_closes);
  RUN_TEST(test_a_does_not_skip_while_typing);
  RUN_TEST(test_explicit_pause_holds_next_letter);
  RUN_TEST(test_a_advances_through_pages);
  RUN_TEST(test_empty_text_closes_with_a);
  RUN_TEST(test_decorated_frames_preserve_text_and_render_identically_in_bands);
  RUN_TEST(test_easter_egg_frame_animation_is_identical_in_full_frame_and_bands);
  RUN_TEST(test_frame_styles_stay_on_the_perimeter_with_every_border);
  RUN_TEST(test_every_character_frame_stays_on_the_perimeter);
  RUN_TEST(test_style_overrides_frame_until_the_next_line);
  return UNITY_END();
}
