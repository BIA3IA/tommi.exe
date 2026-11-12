#pragma once

#include <cstdint>

#include "input.h"
#include "renderer.h"
#include "scene.h"

namespace engine {

// Logica a 30 Hz fissi. Se il disegno è lento recupera al massimo kMaxCatchUp tick,
// poi il gioco rallenta invece di scattare.
class GameLoop : public Drawable {
 public:
  static constexpr uint32_t kTickMs = 1000 / 30;
  static constexpr int kMaxCatchUp = 3;

  bool begin();
  void step();
  SceneManager& scenes() { return scenes_; }

  int fps() const { return fps_; }
  uint32_t frame_ms() const { return frame_ms_; }
  void set_show_stats(bool show) { show_stats_ = show; }

 private:
  void draw(Canvas& canvas) override;
  void between_bands() override;

  Renderer renderer_;
  Input input_;
  SceneManager scenes_;

  uint32_t next_tick_ms_ = 0;
  uint32_t fps_window_start_ms_ = 0;
  int frames_in_window_ = 0;
  int fps_ = 0;
  uint32_t frame_ms_ = 0;
  bool show_stats_ = false;
};

}  // namespace engine
