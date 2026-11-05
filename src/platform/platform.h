#pragma once

// L'unica interfaccia tra il gioco e l'hardware.
// engine/, game/ e companion/ includono solo questo file, mai platform/esp32 o platform/pc.

#include <cstdint>

#include <LovyanGFX.hpp>

namespace platform {

// Bit dei tasti restituiti da buttons(): 1 = premuto in questo istante.
enum Button : uint8_t {
  BTN_UP    = 1 << 0,
  BTN_DOWN  = 1 << 1,
  BTN_LEFT  = 1 << 2,
  BTN_RIGHT = 1 << 3,
  BTN_A     = 1 << 4,
  BTN_B     = 1 << 5,
  BTN_MENU  = 1 << 6,
};

// Display fisico, 480x320 in orizzontale.
constexpr int kScreenWidth  = 480;
constexpr int kScreenHeight = 320;

void init();
lgfx::LGFX_Device& display();
uint8_t buttons();
uint32_t millis();
void log(const char* message);

}  // namespace platform
