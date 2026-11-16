#pragma once

#include <cstdint>

#include "input.h"
#include "renderer.h"
#include "scene.h"
#include "tick.h"

namespace engine {

// Logica a kTicksPerSecond fissi. Se il disegno è lento recupera al massimo kMaxCatchUp tick,
// poi il gioco rallenta invece di scattare.
class GameLoop : public Drawable {
 public:
  static constexpr int kMaxCatchUp = 3;

  bool begin();
  void step();
  SceneManager& scenes() { return scenes_; }

 private:
  void draw(Canvas& canvas) override;
  void between_bands() override;

  Renderer renderer_;
  Input input_;
  SceneManager scenes_;

  uint32_t next_tick_ms_ = 0;
};

}  // namespace engine
