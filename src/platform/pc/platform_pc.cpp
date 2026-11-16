#define LGFX_AUTODETECT
#include <LovyanGFX.hpp>
#include <LGFX_AUTODETECT.hpp>

#include <cstdio>
#include <cerrno>
#include <cstdlib>
#include <cstring>

#include "../platform.h"

namespace platform {
extern int g_argc;
extern char** g_argv;
}  // namespace platform

namespace {

constexpr const char* kSavePath = "save.bin";
constexpr const char* kSaveTempPath = "save.bin.tmp";

LGFX lcd(platform::kScreenWidth, platform::kScreenHeight, 2);
SDL_AudioDeviceID audio_device = 0;
platform::AudioFill audio_fill = nullptr;
void* audio_context = nullptr;

void audio_callback(void*, Uint8* samples, int count) {
  audio_fill(audio_context, samples, static_cast<size_t>(count));
}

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

// Panel_sdl tratta il tasto sinistro del mouse come il pennino.
bool touch(int& x, int& y) { return lcd.getTouch(&x, &y) > 0; }

uint32_t millis() { return SDL_GetTicks(); }

bool audio_begin(uint32_t sample_rate, AudioFill fill, void* context) {
  if (audio_device || !fill || sample_rate != 11025) return false;
  if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
    log(SDL_GetError());
    return false;
  }
  SDL_AudioSpec desired{};
  desired.freq = static_cast<int>(sample_rate);
  desired.format = AUDIO_U8;
  desired.channels = 1;
  desired.samples = 256;
  desired.callback = audio_callback;
  audio_device = SDL_OpenAudioDevice(nullptr, 0, &desired, nullptr, 0);
  if (!audio_device) {
    log(SDL_GetError());
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
    return false;
  }
  audio_fill = fill;
  audio_context = context;
  SDL_PauseAudioDevice(audio_device, 0);
  return true;
}

void audio_end() {
  if (!audio_device) return;
  SDL_CloseAudioDevice(audio_device);
  audio_device = 0;
  audio_fill = nullptr;
  audio_context = nullptr;
  SDL_QuitSubSystem(SDL_INIT_AUDIO);
}

void log(const char* message) { std::printf("%s\n", message); }

void set_backlight(uint8_t) {}

// L’indicatore RGB è disegnato dalla scena, senza alterare i pixel del display qui.
void set_led(uint8_t, uint8_t, uint8_t) {}

bool on_charger() { return has_arg("--charging"); }

// Al risveglio la scheda riparte da capo: qui equivale a chiudere e riaprire il simulatore.
void deep_sleep() {
  log("deep sleep: sulla scheda si sveglia tenendo premuto MENU; il simulatore si chiude");
  std::fflush(stdout);
  std::exit(0);
}

bool has_arg(const char* name) {
  for (int i = 1; i < g_argc; ++i) {
    if (std::strcmp(g_argv[i], name) == 0) return true;
  }
  return false;
}

bool save_read(uint8_t* data, size_t capacity, size_t& size) {
  if (has_arg("--fresh")) return false;
  FILE* f = std::fopen(kSavePath, "rb");
  if (!f) return false;
  size = std::fread(data, 1, capacity, f);
  const bool whole = std::fgetc(f) == EOF && !std::ferror(f);
  std::fclose(f);
  return whole && size > 0;
}

bool save_write(const uint8_t* data, size_t size) {
  // Scrittura su un file temporaneo e rinomina: rename() è atomica, quindi niente file a metà.
  FILE* f = std::fopen(kSaveTempPath, "wb");
  if (!f) return false;
  const bool ok = std::fwrite(data, 1, size, f) == size && std::fflush(f) == 0;
  std::fclose(f);
  return ok && std::rename(kSaveTempPath, kSavePath) == 0;
}

bool postit_read(int slot, uint8_t* data, size_t capacity, size_t& size) {
  char path[32];
  std::snprintf(path, sizeof(path), "postit-%d.bin", slot);
  FILE* file = std::fopen(path, "rb");
  size = 0;
  if (!file) return errno == ENOENT;
  size = std::fread(data, 1, capacity, file);
  const int extra = std::fgetc(file);
  if (extra != EOF || size == 0) size = capacity + 1;
  const bool read = !std::ferror(file);
  const int closed = std::fclose(file);
  return read && closed == 0;
}

bool postit_write(int slot, const uint8_t* data, size_t size) {
  char path[32], temp[36];
  std::snprintf(path, sizeof(path), "postit-%d.bin", slot);
  std::snprintf(temp, sizeof(temp), "%s.tmp", path);
  FILE* file = std::fopen(temp, "wb");
  if (!file) return false;
  const bool written = std::fwrite(data, 1, size, file) == size && std::fflush(file) == 0;
  const int closed = std::fclose(file);
  return written && closed == 0 && std::rename(temp, path) == 0;
}

}  // namespace platform
