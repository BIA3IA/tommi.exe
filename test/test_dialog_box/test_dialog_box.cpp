#include <unity.h>

#include "engine/dialog_box.h"
#include "../support/frame_harness.h"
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
                          Frame::Bia, Frame::Librarian, Frame::Clockkeeper, Frame::Observer, Frame::System};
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
  return UNITY_END();
}
