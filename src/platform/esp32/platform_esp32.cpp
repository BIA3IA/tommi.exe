// E32R40T. Pin presi da lcdwiki.com/4.0inch_ESP32-32E_Display

#include <Arduino.h>
#include <Preferences.h>
#include <atomic>
#include <cstdio>
#include <driver/gpio.h>
#include <driver/i2s.h>
#include <esp_sleep.h>
#include <freertos/semphr.h>

#include <LovyanGFX.hpp>

#include "../platform.h"
#include "../wake_hold.h"
#ifdef TOMMI_USB_CONTROLS
#include "usb_controls.h"
#endif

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
constexpr int kPinMenu = 35;                  // anche il pin che sveglia dal deep sleep
constexpr int kPinLedRgb[] = {22, 16, 17};    // anodo comune: attivi bassi

class LGFX_E32R40T : public lgfx::LGFX_Device {
 public:
  LGFX_E32R40T() {
    {
      auto cfg = bus_.config();
      cfg.spi_host = HSPI_HOST;
      cfg.spi_mode = 0;
      // 80 MHz solo perché i pin sono quelli nativi di HSPI. Fra 40 e 80 non c'è niente: 60 diventa 40.
      cfg.freq_write = 80000000;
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
      // Calibrazione grezza: verificare sulla scheda utilizzata.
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

#ifdef TOMMI_USB_CONTROLS
platform::UsbControls usb_controls;
#else
struct ButtonPin {
  int pin;
  uint8_t button;
};

// Switch verso GND. IO35 non ha pull-up interno: serve 10 kΩ esterna verso 3,3 V.
constexpr ButtonPin kButtons[] = {
    {25, platform::BTN_UP},
    {32, platform::BTN_DOWN},
    {23, platform::BTN_LEFT},
    {19, platform::BTN_RIGHT},
    {18, platform::BTN_A},
    {21, platform::BTN_B},
    {kPinMenu, platform::BTN_MENU},
};
#endif

// In deep sleep i pin restano liberi: ampli, LED e retroilluminazione si accenderebbero a metà.
struct SleepLevel {
  int pin;
  int level;
};
constexpr SleepLevel kSleepLevels[] = {
    {kPinAudioEnable, HIGH}, {kPinBacklight, LOW}, {kPinLedRgb[0], HIGH}, {kPinLedRgb[1], HIGH}, {kPinLedRgb[2], HIGH},
};

[[noreturn]] void sleep_now() {
  for (const auto& p : kSleepLevels) {
    gpio_set_level(static_cast<gpio_num_t>(p.pin), p.level);
    pinMode(p.pin, OUTPUT);
    gpio_hold_en(static_cast<gpio_num_t>(p.pin));
  }
  gpio_deep_sleep_hold_en();
#ifndef TOMMI_USB_CONTROLS
  // Nella prova senza switch IO35 è flottante e sveglierebbe a caso: lì si riparte solo con RST.
  esp_sleep_enable_ext0_wakeup(static_cast<gpio_num_t>(kPinMenu), 0);
#endif
  esp_deep_sleep_start();
}

// Una pressione breve o accidentale riaddormenta la scheda senza accendere lo schermo.
void wait_for_wake_hold() {
  pinMode(kPinMenu, INPUT);
  platform::WakeHold hold(::millis());
  for (;;) {
    const auto state = hold.update(digitalRead(kPinMenu) == LOW, ::millis());
    if (state == platform::WakeHold::State::Awake) return;
    if (state == platform::WakeHold::State::Released) sleep_now();
    delay(5);
  }
}

// Prima i livelli, poi lo sblocco: il pin passa dal valore tenuto allo stesso valore, senza scatti.
void release_sleep_levels() {
  for (const auto& p : kSleepLevels) {
    gpio_set_level(static_cast<gpio_num_t>(p.pin), p.level);
    pinMode(p.pin, OUTPUT);
    gpio_hold_dis(static_cast<gpio_num_t>(p.pin));
  }
  gpio_deep_sleep_hold_dis();
}

}  // namespace

namespace platform {

void init() {
  if (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT0) wait_for_wake_hold();
  // L'ampli spento all'avvio evita il fruscio; il LED posteriore resta sempre spento.
  release_sleep_levels();
  Serial.begin(115200);

#ifndef TOMMI_USB_CONTROLS
  for (const auto& b : kButtons) {
    pinMode(b.pin, b.pin >= 34 ? INPUT : INPUT_PULLUP);
  }
#else
  Serial.println("TOMMI.exe: comandi USB attivi, tasti GPIO esclusi");
#endif

  lcd.init();
  lcd.setRotation(1);
  lcd.setBrightness(255);
  lcd.fillScreen(TFT_BLACK);
}

lgfx::LGFX_Device& display() { return lcd; }

uint8_t buttons() {
#ifdef TOMMI_USB_CONTROLS
  const uint32_t now = ::millis();
  for (int i = 0; i < 64 && Serial.available() > 0; ++i) {
    usb_controls.receive(static_cast<uint8_t>(Serial.read()), now);
  }
  return usb_controls.sample(now);
#else
  uint8_t mask = 0;
  for (const auto& b : kButtons) {
    if (digitalRead(b.pin) == LOW) mask |= b.button;
  }
  return mask;
#endif
}

// Con l'IRQ configurato, a schermo libero è solo una lettura di GPIO: niente SPI.
bool touch(int& x, int& y) {
  if (!lcd.getTouch(&x, &y)) return false;
  // Sulla E32R40T in orizzontale il touch ha X specchiata rispetto al display.
  x = kScreenWidth - 1 - x;
  return true;
}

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

void deep_sleep() {
  audio_end();
  lcd.setBrightness(0);
  lcd.sleep();
#ifdef TOMMI_USB_CONTROLS
  Serial.println("deep sleep: premi RST per svegliare");
#else
  Serial.println("deep sleep: tieni premuto MENU per svegliare");
#endif
  Serial.flush();
  sleep_now();
}

void set_backlight(uint8_t level) { lcd.setBrightness(level); }

namespace {
// IO34 legge la batteria attraverso un partitore. Il rapporto non è documentato: si assume 1:2
// come sulle schede sorelle; il log "caricatore" stampa i mV per controllarlo col tester.
constexpr int kPinBattery = 34;
constexpr uint32_t kBatteryDivider = 2;
constexpr uint32_t kFullMv = 4150;  // col caricatore il TP4054 tiene la batteria a 4,2 V
constexpr uint32_t kRiseMv = 60;    // in carica sale; a batteria scende soltanto
constexpr uint32_t kSampleMs = 5000;
constexpr int kWindow = 24;         // due minuti di campioni
uint32_t battery_samples[kWindow] = {};
int sample_count = 0;
int sample_next = 0;
uint32_t last_sample_ms = 0;
bool charger = false;

uint32_t battery_mv() {
  uint32_t sum = 0;
  for (int i = 0; i < 16; ++i) sum += analogReadMilliVolts(kPinBattery);
  return sum / 16 * kBatteryDivider;
}
}  // namespace

bool on_charger() {
  const uint32_t now = ::millis();
  if (sample_count > 0 && now - last_sample_ms < kSampleMs) return charger;
  last_sample_ms = now;
  const uint32_t mv = battery_mv();
  battery_samples[sample_next] = mv;
  sample_next = (sample_next + 1) % kWindow;
  if (sample_count < kWindow) ++sample_count;
  uint32_t lowest = mv;
  for (int i = 0; i < sample_count; ++i) lowest = battery_samples[i] < lowest ? battery_samples[i] : lowest;
  const bool now_charging = mv >= kFullMv || mv >= lowest + kRiseMv;
  if (now_charging != charger) {
    char line[48];
    std::snprintf(line, sizeof(line), "caricatore: %s (%lu mV)", now_charging ? "si" : "no",
                  static_cast<unsigned long>(mv));
    Serial.println(line);
  }
  charger = now_charging;
  return charger;
}

// Il LED RGB è sul retro della console: resta spento, con i tre pin alti da init().
void set_led(uint8_t, uint8_t, uint8_t) {}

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

bool postit_read(int slot, uint8_t* data, size_t capacity, size_t& size) {
  if (!open_prefs()) return false;
  char key[16];
  std::snprintf(key, sizeof(key), "postit%d", slot);
  size = prefs.getBytesLength(key);
  if (size == 0) return true;
  if (size > capacity) return true;
  return prefs.getBytes(key, data, size) == size;
}

bool postit_write(int slot, const uint8_t* data, size_t size) {
  if (!open_prefs()) return false;
  char key[16];
  std::snprintf(key, sizeof(key), "postit%d", slot);
  return prefs.putBytes(key, data, size) == size;
}

}  // namespace platform
