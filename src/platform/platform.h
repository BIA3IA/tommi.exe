#pragma once

#include <cstddef>
#include <cstdio>
#include <cstdint>

#include <LovyanGFX.hpp>

namespace platform {

enum Button : uint8_t {
  BTN_UP    = 1 << 0,
  BTN_DOWN  = 1 << 1,
  BTN_LEFT  = 1 << 2,
  BTN_RIGHT = 1 << 3,
  BTN_A     = 1 << 4,
  BTN_B     = 1 << 5,
  BTN_MENU  = 1 << 6,
};

constexpr int kScreenWidth  = 480;
constexpr int kScreenHeight = 320;

void init();
lgfx::LGFX_Device& display();
uint8_t buttons();
// Pennino: true finché lo schermo è premuto; x e y in pixel dello schermo.
bool touch(int& x, int& y);
uint32_t millis();
void log(const char* message);

// Il salvataggio è un blocco di byte. Una scrittura interrotta lascia il vecchio o il nuovo, mai metà.
bool save_read(uint8_t* data, size_t capacity, size_t& size);
bool save_write(const uint8_t* data, size_t size);

// Album separato dal checkpoint. size=0 indica uno spazio vuoto; size>capacity un record troppo grande.
bool postit_read(int slot, uint8_t* data, size_t capacity, size_t& size);
bool postit_write(int slot, const uint8_t* data, size_t size);

// 0 spento, 255 massimo. Nel simulatore non fa niente.
void set_backlight(uint8_t level);

// Attaccata al caricatore? La scheda non ha un segnale apposta: lo deduce dalla tensione della
// batteria (piena, o in salita). Nel simulatore vale con --charging.
bool on_charger();

// Intensità RGB: 0 spento, 255 massimo. Sulla scheda il LED resta spento; nel simulatore
// l'indicatore lo disegna la scena.
void set_led(uint8_t red, uint8_t green, uint8_t blue);

// Opzioni da riga di comando (solo nel simulatore; sulla scheda sempre false).
bool has_arg(const char* name);

// Spegne schermo e audio e addormenta la scheda: la RAM si perde. Ci si sveglia tenendo premuto
// MENU per WakeHold::kHoldMs (nella build esp32_usb, senza switch, con RST) e si riparte da capo
// come all'accensione. Sulla scheda non ritorna; il simulatore si chiude.
void deep_sleep();

using AudioFill = void (*)(void* context, uint8_t* samples, size_t count);
bool audio_begin(uint32_t sample_rate, AudioFill fill, void* context);
void audio_end();

}  // namespace platform
