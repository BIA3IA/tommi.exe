#pragma once

#include <cstdint>

#include "canvas.h"
#include "input.h"

namespace engine {

class Scene {
 public:
  virtual ~Scene() = default;
  virtual void enter() {}
  virtual void update(const Input& input) = 0;
  virtual void draw(Canvas& canvas) = 0;
  virtual void exit() {}
};

// Durante la dissolvenza la scena continua ad animarsi ma non riceve tasti.
class SceneManager {
 public:
  static constexpr int kDefaultFadeTicks = 8;

  void start(Scene* scene);
  void change(Scene* next, int fade_ticks = kDefaultFadeTicks);

  void update(const Input& input);
  void draw(Canvas& canvas);

  bool transitioning() const { return phase_ != Phase::None; }
  Scene* current() const { return current_; }

 private:
  enum class Phase : uint8_t { None, Out, In };

  Scene* current_ = nullptr;
  Scene* next_ = nullptr;
  Phase phase_ = Phase::None;
  int fade_ticks_ = kDefaultFadeTicks;
  int tick_ = 0;
};

// level: 0 nero, 256 invariato.
void darken(Canvas& canvas, int level);

}  // namespace engine
