#pragma once

#include <cstddef>
#include <cstdint>

namespace platform::fake {

void pull_audio(uint8_t* samples, size_t count);
uint32_t audio_sample_rate();
uint32_t led_rgb();  // 0xRRGGBB, ultimo colore richiesto
uint8_t backlight();

void set_buttons(uint8_t mask);
void set_charger(bool on);
int deep_sleeps();  // quante volte il gioco ha chiesto il deep sleep
void set_touch(bool down, int x = 0, int y = 0);
void set_millis(uint32_t ms);
void advance_millis(uint32_t ms);

void clear_save();
void clear_postits();
void fail_postit_writes(bool fail);
uint8_t* save_bytes(size_t& size);  // per rovinarlo apposta nei test

}  // namespace platform::fake
