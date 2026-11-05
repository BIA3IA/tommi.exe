#pragma once

#include <cstdint>

#include "side_scene.h"

namespace game {

// La schermata finale dell'epilogo (STORIA §10).
class BirthdayScene : public SideScene {
 public:
  explicit BirthdayScene(engine::SceneManager& scenes) : scenes_(scenes) {}

  void open(engine::Scene* back) override;
  bool finished() const override { return finished_; }

  void enter() override { ticks_ = 0; }
  void update(const engine::Input& input) override;
  void draw(engine::Canvas& canvas) override;

 private:
  engine::SceneManager& scenes_;
  engine::Scene* back_ = nullptr;
  bool finished_ = true;
  uint32_t ticks_ = 0;
};

}  // namespace game
