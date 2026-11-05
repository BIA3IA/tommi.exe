#define LGFX_AUTODETECT
#include <LovyanGFX.hpp>
#include <LGFX_AUTODETECT.hpp>

#include <cstdio>

#include "../platform.h"

namespace {

LGFX lcd(platform::kScreenWidth, platform::kScreenHeight, 2);

struct KeyBinding {
  SDL_Scancode scancode;
  uint8_t button;
};

constexpr KeyBinding kBindings[] = {
    {SDL_SCANCODE_UP, platform::BTN_UP},
    {SDL_SCANCODE_DOWN, platform::BTN_DOWN},
    {SDL_SCANCODE_LEFT, platform::BTN_LEFT},
    {SDL_SCANCODE_RIGHT, platform::BTN_RIGHT},
    {SDL_SCANCODE_Z, platform::BTN_A},
    {SDL_SCANCODE_SPACE, platform::BTN_A},
    {SDL_SCANCODE_X, platform::BTN_B},
    {SDL_SCANCODE_BACKSPACE, platform::BTN_B},
    {SDL_SCANCODE_RETURN, platform::BTN_MENU},
    {SDL_SCANCODE_ESCAPE, platform::BTN_MENU},
};

}  // namespace

namespace platform {

void init() {
  // Altrimenti L, R e 1..6 ruotano e zoomano la finestra anche senza Ctrl.
  lgfx::Panel_sdl::setShortcutKeymod(KMOD_LCTRL);
  lcd.init();
  lcd.setRotation(0);
  lcd.fillScreen(TFT_BLACK);
}

lgfx::LGFX_Device& display() { return lcd; }

uint8_t buttons() {
  const uint8_t* keys = SDL_GetKeyboardState(nullptr);
  uint8_t mask = 0;
  for (const auto& binding : kBindings) {
    if (keys[binding.scancode]) mask |= binding.button;
  }
  return mask;
}

uint32_t millis() { return SDL_GetTicks(); }

void log(const char* message) { std::printf("%s\n", message); }

}  // namespace platform
