// Scheda ESP32-32E 4.0" (E32R40T): ST7796 480x320 SPI, touch XPT2046, tasti meccanici.
// Pin dalla tabella "ESP32 Pin Assignment" di lcdwiki.com/4.0inch_ESP32-32E_Display.

#include <Arduino.h>

#include <LovyanGFX.hpp>

#include "../platform.h"

namespace {

// LCD e touch condividono lo stesso bus SPI (pin nativi HSPI: 14/13/12).
constexpr int kPinSclk = 14;
constexpr int kPinMosi = 13;
constexpr int kPinMiso = 12;
constexpr int kPinLcdCs = 15;
constexpr int kPinLcdDc = 2;
constexpr int kPinBacklight = 27;  // attivo alto
constexpr int kPinTouchCs = 33;
constexpr int kPinTouchIrq = 36;

constexpr int kPinAudioEnable = 4;            // attivo basso
constexpr int kPinLedRgb[] = {22, 16, 17};    // anodo comune: attivi bassi

class LGFX_E32R40T : public lgfx::LGFX_Device {
 public:
  LGFX_E32R40T() {
    {
      auto cfg = bus_.config();
      cfg.spi_host = HSPI_HOST;
      cfg.spi_mode = 0;
      cfg.freq_write = 40000000;  // da alzare in A2 se il display regge
      cfg.freq_read = 16000000;
      cfg.spi_3wire = false;
      cfg.use_lock = true;
      cfg.dma_channel = SPI_DMA_CH_AUTO;
      cfg.pin_sclk = kPinSclk;
      cfg.pin_mosi = kPinMosi;
      cfg.pin_miso = kPinMiso;
      cfg.pin_dc = kPinLcdDc;
      bus_.config(cfg);
      panel_.setBus(&bus_);
    }
    {
      auto cfg = panel_.config();
      cfg.pin_cs = kPinLcdCs;
      cfg.pin_rst = -1;  // il reset del display è collegato a EN
      cfg.pin_busy = -1;
      cfg.panel_width = 320;
      cfg.panel_height = 480;
      cfg.readable = true;
      cfg.invert = false;     // A2: se i colori escono "in negativo", mettere true
      cfg.rgb_order = false;  // A2: se rosso e blu sono scambiati, mettere true
      cfg.bus_shared = true;
      panel_.config(cfg);
    }
    {
      auto cfg = light_.config();
      cfg.pin_bl = kPinBacklight;
      cfg.invert = false;
      cfg.freq = 44100;
      cfg.pwm_channel = 7;
      light_.config(cfg);
      panel_.setLight(&light_);
    }
    {
      // Valori grezzi provvisori: la calibrazione vera è la tappa A3.
      auto cfg = touch_.config();
      cfg.x_min = 0;
      cfg.x_max = 4095;
      cfg.y_min = 0;
      cfg.y_max = 4095;
      cfg.pin_int = kPinTouchIrq;
      cfg.bus_shared = true;
      cfg.spi_host = HSPI_HOST;
      cfg.freq = 1000000;
      cfg.pin_sclk = kPinSclk;
      cfg.pin_mosi = kPinMosi;
      cfg.pin_miso = kPinMiso;
      cfg.pin_cs = kPinTouchCs;
      touch_.config(cfg);
      panel_.setTouch(&touch_);
    }
    setPanel(&panel_);
  }

 private:
  lgfx::Panel_ST7796 panel_;
  lgfx::Bus_SPI bus_;
  lgfx::Light_PWM light_;
  lgfx::Touch_XPT2046 touch_;
};

LGFX_E32R40T lcd;

struct ButtonPin {
  int pin;
  uint8_t button;
};

// Ogni switch va tra il GPIO e GND (premuto = LOW).
// IO35 non ha pull-up interno: serve la resistenza esterna da 10 kΩ verso 3,3 V.
constexpr ButtonPin kButtons[] = {
    {25, platform::BTN_UP},
    {32, platform::BTN_DOWN},
    {21, platform::BTN_LEFT},
    {18, platform::BTN_RIGHT},
    {19, platform::BTN_A},
    {23, platform::BTN_B},
    {35, platform::BTN_MENU},
};

}  // namespace

namespace platform {

void init() {
  Serial.begin(115200);

  // Amplificatore spento e LED spento finché non servono (evita fruscio e LED accesi a caso).
  pinMode(kPinAudioEnable, OUTPUT);
  digitalWrite(kPinAudioEnable, HIGH);
  for (int pin : kPinLedRgb) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, HIGH);
  }

  for (const auto& b : kButtons) {
    pinMode(b.pin, b.pin >= 34 ? INPUT : INPUT_PULLUP);
  }

  lcd.init();
  lcd.setRotation(1);  // orizzontale, 480x320
  lcd.setBrightness(255);
  lcd.fillScreen(TFT_BLACK);
}

lgfx::LGFX_Device& display() { return lcd; }

uint8_t buttons() {
  uint8_t mask = 0;
  for (const auto& b : kButtons) {
    if (digitalRead(b.pin) == LOW) mask |= b.button;
  }
  return mask;
}

uint32_t millis() { return ::millis(); }

void log(const char* message) { Serial.println(message); }

}  // namespace platform
