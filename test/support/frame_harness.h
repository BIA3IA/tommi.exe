#pragma once

// Schermate intere per i test di disegno. Uso: #include "../support/frame_harness.h".

#include <unity.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <type_traits>
#include <vector>

#include "engine/canvas.h"
#include "engine/scene.h"

namespace harness {

// Pixel come li tiene il canvas, con i byte scambiati.
using Frame = std::vector<uint16_t>;

// Disegna a fasce come il gioco una scena o una funzione (Canvas&): con fasce di altezza
// diversa il risultato deve restare uguale.
template <typename Draw>
Frame capture(Draw&& draw, int band_height = 32) {
  constexpr int kW = engine::Canvas::kWidth;
  Frame frame(kW * engine::Canvas::kHeight);
  LGFX_Sprite band;
  band.setColorDepth(16);
  band.createSprite(kW, band_height);
  for (int top = 0; top < engine::Canvas::kHeight; top += band_height) {
    engine::Canvas canvas(band, top);
    canvas.fill(TFT_BLACK);
    if constexpr (std::is_base_of_v<engine::Scene, std::decay_t<Draw>>) {
      draw.draw(canvas);
    } else {
      draw(canvas);
    }
    std::copy(canvas.row(top), canvas.row(top) + kW * band_height, frame.begin() + top * kW);
  }
  return frame;
}

inline uint32_t render_hash(engine::Scene& scene, int x = 0, int y = 0, int width = engine::Canvas::kWidth,
                            int height = engine::Canvas::kHeight) {
  const Frame frame = capture(scene);
  uint32_t hash = 2166136261u;
  for (int py = y; py < y + height; ++py) {
    for (int px = x; px < x + width; ++px) hash = (hash ^ frame[py * engine::Canvas::kWidth + px]) * 16777619u;
  }
  return hash;
}

// Con TOMMI_FRAMES=<cartella> salva lo schermo come PPM: serve per guardare le scene senza finestra.
inline void snapshot(const Frame& frame, const char* name) {
  const char* dir = std::getenv("TOMMI_FRAMES");
  if (!dir) return;
  char path[256];
  std::snprintf(path, sizeof(path), "%s/%s.ppm", dir, name);
  FILE* file = std::fopen(path, "wb");
  TEST_ASSERT_NOT_NULL_MESSAGE(file, path);
  std::fprintf(file, "P6\n%d %d\n255\n", engine::Canvas::kWidth, engine::Canvas::kHeight);
  for (uint16_t pixel : frame) {
    const uint16_t value = static_cast<uint16_t>((pixel >> 8) | (pixel << 8));
    const unsigned char rgb[] = {static_cast<unsigned char>((value >> 11) << 3),
                                 static_cast<unsigned char>(((value >> 5) & 63) << 2),
                                 static_cast<unsigned char>((value & 31) << 3)};
    std::fwrite(rgb, 1, sizeof(rgb), file);
  }
  std::fclose(file);
}

inline void snapshot(engine::Scene& scene, const char* name) {
  if (std::getenv("TOMMI_FRAMES")) snapshot(capture(scene), name);
}

}  // namespace harness
