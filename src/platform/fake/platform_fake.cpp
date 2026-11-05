#define LGFX_AUTODETECT
#include <LovyanGFX.hpp>
#include <LGFX_AUTODETECT.hpp>

#include <cstdio>

#include "../platform.h"
#include "fake_control.h"

namespace {

LGFX lcd(platform::kScreenWidth, platform::kScreenHeight);
uint8_t fake_buttons = 0;
uint32_t fake_millis = 0;

}  // namespace

namespace platform {

void init() {}
lgfx::LGFX_Device& display() { return lcd; }
uint8_t buttons() { return fake_buttons; }
uint32_t millis() { return fake_millis; }
void log(const char* message) { std::printf("%s\n", message); }

namespace fake {
void set_buttons(uint8_t mask) { fake_buttons = mask; }
void set_millis(uint32_t ms) { fake_millis = ms; }
void advance_millis(uint32_t ms) { fake_millis += ms; }
}  // namespace fake

}  // namespace platform
