// Tappa A1: un quadrato che si muove con le frecce, uguale su PC e sulla scheda.
// Logica a 30 Hz fissi; si ridisegna solo dopo un tick di logica.

#include <algorithm>
#include <cstdio>

#include "engine/input.h"
#include "engine/renderer.h"
#include "platform/platform.h"

namespace {

constexpr uint32_t kTickMs = 1000 / 30;
constexpr int kSquareSize = 16;
constexpr int kSpeed = 2;  // pixel per tick, in coordinate 240x160

engine::Renderer renderer;
engine::Input input;

int square_x = (engine::Renderer::kWidth - kSquareSize) / 2;
int square_y = (engine::Renderer::kHeight - kSquareSize) / 2;
bool square_alt_color = false;

uint32_t last_tick_ms = 0;
uint32_t fps_window_start_ms = 0;
int frames_in_window = 0;
int fps = 0;
uint32_t present_ms = 0;

void update() {
  input.update();
  if (input.held(platform::BTN_LEFT)) square_x -= kSpeed;
  if (input.held(platform::BTN_RIGHT)) square_x += kSpeed;
  if (input.held(platform::BTN_UP)) square_y -= kSpeed;
  if (input.held(platform::BTN_DOWN)) square_y += kSpeed;
  if (input.pressed(platform::BTN_A)) square_alt_color = !square_alt_color;

  square_x = std::clamp(square_x, 0, engine::Renderer::kWidth - kSquareSize);
  square_y = std::clamp(square_y, 0, engine::Renderer::kHeight - kSquareSize);
}

void draw() {
  auto& c = renderer.canvas();
  c.fillScreen(TFT_BLACK);
  c.drawRect(0, 0, c.width(), c.height(), TFT_DARKGREY);
  c.fillRect(square_x, square_y, kSquareSize, kSquareSize, square_alt_color ? TFT_CYAN : TFT_MAGENTA);

  char info[32];
  std::snprintf(info, sizeof(info), "%d fps  %lu ms", fps, static_cast<unsigned long>(present_ms));
  c.setTextColor(TFT_WHITE);
  c.drawString(info, 4, 4);
}

}  // namespace

void setup() {
  platform::init();
  if (!renderer.begin(platform::display())) {
    platform::log("ERRORE: memoria insufficiente per il buffer 240x160");
    while (true) {
    }
  }
  last_tick_ms = platform::millis();
  fps_window_start_ms = last_tick_ms;
}

void loop() {
  const uint32_t now = platform::millis();
  input.poll(now);
  if (now - last_tick_ms < kTickMs) {
    lgfx::delay(1);
    return;
  }
  // Se il disegno resta indietro non si recuperano tick in blocco: il gioco rallenta invece di scattare.
  last_tick_ms = (now - last_tick_ms > kTickMs * 4) ? now : last_tick_ms + kTickMs;

  update();
  draw();

  const uint32_t before = platform::millis();
  renderer.present();
  present_ms = platform::millis() - before;

  ++frames_in_window;
  if (now - fps_window_start_ms >= 1000) {
    fps = frames_in_window;
    frames_in_window = 0;
    fps_window_start_ms = now;
  }
}
