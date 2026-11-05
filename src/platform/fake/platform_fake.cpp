#define LGFX_AUTODETECT
#include <LovyanGFX.hpp>
#include <LGFX_AUTODETECT.hpp>

#include <cstdio>
#include <cstring>

#include "../platform.h"
#include "fake_control.h"

namespace {

LGFX lcd(platform::kScreenWidth, platform::kScreenHeight);
uint8_t fake_buttons = 0;
uint32_t fake_millis = 0;
platform::AudioFill audio_fill = nullptr;
void* audio_context = nullptr;
uint32_t audio_rate = 0;

}  // namespace

namespace platform {

void init() {}
lgfx::LGFX_Device& display() { return lcd; }
uint8_t buttons() { return fake_buttons; }
uint32_t millis() { return fake_millis; }
void log(const char* message) { std::printf("%s\n", message); }

bool audio_begin(uint32_t sample_rate, AudioFill fill, void* context) {
  if (audio_fill || !fill || sample_rate != 11025) return false;
  audio_fill = fill;
  audio_context = context;
  audio_rate = sample_rate;
  return true;
}

void audio_end() {
  audio_fill = nullptr;
  audio_context = nullptr;
  audio_rate = 0;
}

namespace fake {
void pull_audio(uint8_t* samples, size_t count) {
  if (audio_fill) audio_fill(audio_context, samples, count);
  else std::memset(samples, 128, count);
}
uint32_t audio_sample_rate() { return audio_rate; }
void set_buttons(uint8_t mask) { fake_buttons = mask; }
void set_millis(uint32_t ms) { fake_millis = ms; }
void advance_millis(uint32_t ms) { fake_millis += ms; }
}  // namespace fake

}  // namespace platform
