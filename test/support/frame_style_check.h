#pragma once

// Una cornice decorata non deve toccare testo, ritratto né niente fuori dal riquadro.

#include <unity.h>

#include "engine/dialog_box.h"
#include "frame_harness.h"
#include "platform/fake/fake_control.h"

namespace harness {

// Un box nuovo a ogni ripresa: stesso tick, quindi stesso lampeggio dell'indicatore.
inline Frame dialog_shot(const engine::DialogBox::FrameStyle* style, bool on_top, int band_height) {
  engine::DialogBox box;
  engine::DialogBox::Line line;
  line.text = "Il testo resta leggibile.\nAnche sulla seconda riga.\nE pure sulla terza, fino in fondo.";
  line.asterisk = false;
  line.portrait = gen::img::find("portraits/bia_neutral");
  TEST_ASSERT_NOT_NULL(line.portrait);
  line.style = style;
  box.set_on_top(on_top);
  box.open(line);
  engine::Input input;
  uint32_t ms = 0;
  platform::fake::set_buttons(platform::BTN_B);
  for (int i = 0; i < 33; ++i) input.poll(++ms);
  platform::fake::set_buttons(0);
  for (int i = 0; i < 10; ++i) input.poll(++ms);
  input.update();
  box.update(input);
  return capture([&](engine::Canvas& canvas) { box.draw(canvas); }, band_height);
}

inline void check_frame_style(const engine::DialogBox::FrameStyle& style, const char* name) {
  using engine::DialogBox;
  TEST_ASSERT_TRUE_MESSAGE(DialogBox::fits(style), name);
  for (bool on_top : {false, true}) {
    const int top = DialogBox::box_y(on_top);
    const Frame plain = dialog_shot(nullptr, on_top, 320);
    const Frame full = dialog_shot(&style, on_top, 320);
    for (int height : {32, 64}) {
      const Frame bands = dialog_shot(&style, on_top, height);
      TEST_ASSERT_EQUAL_UINT16_ARRAY_MESSAGE(full.data(), bands.data(), full.size(), name);
    }
    // Bordo nei primi 8 pixel, motivi entro kMaxMotifH: in mezzo tutto come nel riquadro semplice.
    for (int y = DialogBox::kMaxMotifH; y < DialogBox::kHeight - DialogBox::kMaxMotifH; ++y) {
      for (int x = 8; x < DialogBox::kWidth - 8; ++x) {
        const int at = (top + y) * 480 + DialogBox::kX + x;
        if (plain[at] != full[at]) {
          char message[96];
          std::snprintf(message, sizeof(message), "%s: pixel (%d, %d) del riquadro", name, x, y);
          TEST_FAIL_MESSAGE(message);
        }
      }
    }
    for (int y = 0; y < 320; ++y) {
      for (int x = 0; x < 480; ++x) {
        if (y >= top && y < top + DialogBox::kHeight && x >= DialogBox::kX && x < DialogBox::kX + DialogBox::kWidth)
          continue;
        TEST_ASSERT_EQUAL_HEX16_MESSAGE(0, full[y * 480 + x], name);
      }
    }
  }
}

}  // namespace harness
