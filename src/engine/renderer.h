#pragma once

#include <cstdint>

#include <LovyanGFX.hpp>

namespace engine {

// Il gioco disegna in un buffer 240x160; present() lo copia sul display ingrandito 2x.
class Renderer {
 public:
  static constexpr int kWidth = 240;
  static constexpr int kHeight = 160;
  static constexpr int kScale = 2;

  bool begin(lgfx::LGFX_Device& display);
  LGFX_Sprite& canvas() { return canvas_; }
  void present();

 private:
  lgfx::LGFX_Device* display_ = nullptr;
  LGFX_Sprite canvas_;
  // Due righe ingrandite (480 px x 2 righe): una si riempie mentre l'altra parte via DMA.
  lgfx::swap565_t line_buffers_[2][kWidth * kScale * kScale];
};

}  // namespace engine
