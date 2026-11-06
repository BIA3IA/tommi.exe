// E32R40T. Pin presi da lcdwiki.com/4.0inch_ESP32-32E_Display

#include <Arduino.h>
#include <Preferences.h>
#include <atomic>
#include <driver/i2s.h>
#include <freertos/semphr.h>

#include <LovyanGFX.hpp>

#include "../platform.h"

namespace {

// LCD e touch condividono il bus SPI.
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
// Canali 0/1 (timer 0) e 2 (timer 1); la retroilluminazione usa 7 (timer 3).
constexpr uint8_t kLedChannels[] = {0, 1, 2};
bool led_ready = false;

class LGFX_E32R40T : public lgfx::LGFX_Device {
 public:
  LGFX_E32R40T() {
    {
      auto cfg = bus_.config();
      cfg.spi_host = HSPI_HOST;
      cfg.spi_mode = 0;
      cfg.freq_write = 40000000;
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
      cfg.pin_rst = -1;  // collegato a EN
      cfg.pin_busy = -1;
      cfg.panel_width = 320;
      cfg.panel_height = 480;
      cfg.readable = true;
      cfg.invert = false;
      cfg.rgb_order = false;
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
      // Da calibrare (A3).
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

constexpr size_t kAudioSamples = 128;
platform::AudioFill audio_fill = nullptr;
void* audio_context = nullptr;
TaskHandle_t audio_task = nullptr;
StaticTask_t audio_task_storage;
StackType_t audio_stack[2048];
StaticSemaphore_t audio_done_storage;
SemaphoreHandle_t audio_done = nullptr;
std::atomic<bool> audio_running{false};

void audio_worker(void*) {
  uint8_t samples[kAudioSamples];
  uint16_t output[kAudioSamples];
  unsigned silent_blocks = 3;
  while (audio_running.load(std::memory_order_acquire)) {
    audio_fill(audio_context, samples, kAudioSamples);
    bool audible = false;
    for (size_t i = 0; i < kAudioSamples; ++i) {
      audible |= samples[i] != 128;
      // Il mono I2S legacy scambia le coppie di campioni a 16 bit.
      output[i ^ 1] = static_cast<uint16_t>(samples[i]) << 8;
    }
    if (audible) {
      silent_blocks = 0;
      digitalWrite(kPinAudioEnable, LOW);
    }
    size_t written = 0;
    if (i2s_write(I2S_NUM_0, output, sizeof(output), &written, pdMS_TO_TICKS(100)) != ESP_OK ||
        written != sizeof(output)) {
      platform::log("Scrittura audio I2S fallita");
      break;
    }
    // Prima di spegnere l'ampli devono uscire anche i due buffer DMA.
    if (!audible && silent_blocks < 3 && ++silent_blocks == 3) {
      digitalWrite(kPinAudioEnable, HIGH);
    }
  }
  digitalWrite(kPinAudioEnable, HIGH);
  xSemaphoreGive(audio_done);
  vTaskSuspend(nullptr);
}

struct ButtonPin {
  int pin;
  uint8_t button;
};

// Switch verso GND. IO35 non ha pull-up interno: serve 10 kΩ esterna verso 3,3 V.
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

  // Ampli e LED spenti finché non servono: l'ampli acceso fruscia.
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
  lcd.setRotation(1);
  lcd.setBrightness(255);
  lcd.fillScreen(TFT_BLACK);

  for (uint8_t channel : kLedChannels) {
    if (ledcSetup(channel, 5000, 8) == 0) {
      log("PWM LED RGB non disponibile");
      return;
    }
    ledcWrite(channel, 255);  // alto costante: spento, prima di collegare il pin
  }
  for (int i = 0; i < 3; ++i) ledcAttachPin(kPinLedRgb[i], kLedChannels[i]);
  led_ready = true;
}

lgfx::LGFX_Device& display() { return lcd; }

uint8_t buttons() {
  uint8_t mask = 0;
  for (const auto& b : kButtons) {
    if (digitalRead(b.pin) == LOW) mask |= b.button;
  }
  return mask;
}

// Con l'IRQ configurato, a schermo libero è solo una lettura di GPIO: niente SPI.
bool touch(int& x, int& y) { return lcd.getTouch(&x, &y) > 0; }

uint32_t millis() { return ::millis(); }

bool audio_begin(uint32_t sample_rate, AudioFill fill, void* context) {
  if (audio_task || !fill || sample_rate != 11025) return false;
  pinMode(kPinAudioEnable, OUTPUT);
  digitalWrite(kPinAudioEnable, HIGH);
  i2s_config_t config{};
  config.mode = static_cast<i2s_mode_t>(I2S_MODE_MASTER | I2S_MODE_TX | I2S_MODE_DAC_BUILT_IN);
  config.sample_rate = sample_rate;
  config.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
  config.channel_format = I2S_CHANNEL_FMT_ONLY_LEFT;
  config.communication_format = I2S_COMM_FORMAT_STAND_MSB;
  config.dma_buf_count = 2;
  config.dma_buf_len = kAudioSamples;
  config.tx_desc_auto_clear = true;
  if (i2s_driver_install(I2S_NUM_0, &config, 0, nullptr) != ESP_OK) return false;
  if (i2s_set_dac_mode(I2S_DAC_CHANNEL_LEFT_EN) != ESP_OK) {
    i2s_driver_uninstall(I2S_NUM_0);
    return false;
  }
  audio_fill = fill;
  audio_context = context;
  audio_done = xSemaphoreCreateBinaryStatic(&audio_done_storage);
  audio_running.store(true, std::memory_order_release);
  audio_task = xTaskCreateStaticPinnedToCore(audio_worker, "audio", sizeof(audio_stack), nullptr, 2,
                                            audio_stack, &audio_task_storage, xPortGetCoreID());
  if (!audio_task) {
    audio_running.store(false, std::memory_order_release);
    i2s_set_dac_mode(I2S_DAC_CHANNEL_DISABLE);
    i2s_driver_uninstall(I2S_NUM_0);
    return false;
  }
  return true;
}

void audio_end() {
  if (!audio_task) return;
  audio_running.store(false, std::memory_order_release);
  xSemaphoreTake(audio_done, portMAX_DELAY);
  vTaskDelete(audio_task);
  audio_task = nullptr;
  i2s_set_dac_mode(I2S_DAC_CHANNEL_DISABLE);
  i2s_driver_uninstall(I2S_NUM_0);
  audio_fill = nullptr;
  audio_context = nullptr;
  digitalWrite(kPinAudioEnable, HIGH);
}

void log(const char* message) { Serial.println(message); }

void set_backlight(uint8_t level) { lcd.setBrightness(level); }

void set_led(uint8_t red, uint8_t green, uint8_t blue) {
  if (!led_ready) return;
  const uint8_t values[] = {red, green, blue};
  for (int i = 0; i < 3; ++i) ledcWrite(kLedChannels[i], 255 - values[i]);
}

bool has_arg(const char*) { return false; }

namespace {
Preferences prefs;
bool prefs_open = false;

bool open_prefs() {
  if (!prefs_open) prefs_open = prefs.begin("tommi", false);
  return prefs_open;
}
}  // namespace

// In NVS la scrittura di una chiave è atomica: dopo uno spegnimento resta il valore vecchio o il nuovo.
bool save_read(uint8_t* data, size_t capacity, size_t& size) {
  if (!open_prefs()) return false;
  const size_t length = prefs.getBytesLength("save");
  if (length == 0 || length > capacity) return false;
  size = prefs.getBytes("save", data, length);
  return size == length;
}

bool save_write(const uint8_t* data, size_t size) {
  return open_prefs() && prefs.putBytes("save", data, size) == size;
}

}  // namespace platform
