#pragma once

#include "../engine/scene.h"

namespace game {

// Una scena che uno script apre con "special" e da cui si torna alla stanza quando ha finito.
class SideScene : public engine::Scene {
 public:
  virtual void open(engine::Scene* back) = 0;
  virtual bool finished() const = 0;
};

}  // namespace game
