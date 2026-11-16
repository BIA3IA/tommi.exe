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
bool fake_touched = false;
int fake_touch_x = 0;
int fake_touch_y = 0;
uint32_t fake_millis = 0;
platform::AudioFill audio_fill = nullptr;
void* audio_context = nullptr;
uint32_t audio_rate = 0;
uint32_t fake_led = 0;
uint8_t fake_backlight = 255;
bool fake_charger = false;
int fake_deep_sleeps = 0;

}  // namespace

namespace platform {

void init() { fake_led = 0; }
lgfx::LGFX_Device& display() { return lcd; }
uint8_t buttons() { return fake_buttons; }
bool touch(int& x, int& y) {
  x = fake_touch_x;
  y = fake_touch_y;
  return fake_touched;
}
uint32_t millis() { return fake_millis; }
void log(const char* message) { std::printf("%s\n", message); }

void set_backlight(uint8_t level) { fake_backlight = level; }

bool on_charger() { return fake_charger; }

void deep_sleep() { ++fake_deep_sleeps; }

void set_led(uint8_t red, uint8_t green, uint8_t blue) {
  fake_led = (static_cast<uint32_t>(red) << 16) | (static_cast<uint32_t>(green) << 8) | blue;
}

bool has_arg(const char*) { return false; }

namespace {
uint8_t fake_save[4096];
size_t fake_save_size = 0;
}  // namespace

bool save_read(uint8_t* data, size_t capacity, size_t& size) {
  if (fake_save_size == 0 || fake_save_size > capacity) return false;
  std::memcpy(data, fake_save, fake_save_size);
  size = fake_save_size;
  return true;
}

bool save_write(const uint8_t* data, size_t size) {
  if (size > sizeof(fake_save)) return false;
  std::memcpy(fake_save, data, size);
  fake_save_size = size;
  return true;
}

namespace fake {
void clear_save() { fake_save_size = 0; }
uint8_t* save_bytes(size_t& size) {
  size = fake_save_size;
  return fake_save;
}
}  // namespace fake

namespace {
uint8_t postits[8][1200] = {};
size_t postit_sizes[8] = {};
bool postit_failure = false;
}

bool postit_read(int slot, uint8_t* data, size_t capacity, size_t& size) {
  if (slot < 0 || slot >= 8) return false;
  size = postit_sizes[slot];
  if (size > capacity) return true;
  std::memcpy(data, postits[slot], size);
  return true;
}

bool postit_write(int slot, const uint8_t* data, size_t size) {
  if (postit_failure || slot < 0 || slot >= 8 || size > sizeof(postits[slot])) return false;
  std::memcpy(postits[slot], data, size);
  postit_sizes[slot] = size;
  return true;
}

namespace fake {
void clear_postits() {
  for (auto& size : postit_sizes) size = 0;
  postit_failure = false;
}
void fail_postit_writes(bool fail) { postit_failure = fail; }
}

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
uint32_t led_rgb() { return fake_led; }
uint8_t backlight() { return fake_backlight; }
void set_buttons(uint8_t mask) { fake_buttons = mask; }
void set_charger(bool on) { fake_charger = on; }
int deep_sleeps() { return fake_deep_sleeps; }
void set_touch(bool down, int x, int y) {
  fake_touched = down;
  fake_touch_x = x;
  fake_touch_y = y;
}
void set_millis(uint32_t ms) { fake_millis = ms; }
void advance_millis(uint32_t ms) { fake_millis += ms; }
}  // namespace fake

}  // namespace platform
