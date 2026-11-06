#pragma once

#include <cstdint>

#include "../generated/images.h"
#include "canvas.h"

namespace engine {

// L'ordine coincide con le righe dei fogli di sprite.
enum class Facing : uint8_t { Down, Right, Up, Left };

bool parse_facing(const char* name, Facing& out);

class Actor {
 public:
  void setup(const gen::img::Image* sheet) { sheet_ = sheet; }
  void place(int x, int y) {
    x_ = x;
    y_ = y;
  }
  void face(Facing facing) { facing_ = facing; }
  void set_walking(bool walking);

  void update() { ++ticks_; }
  void draw(Canvas& canvas) const;

  int x() const { return x_; }
  int y() const { return y_; }
  Facing facing() const { return facing_; }
  const gen::img::Image* sheet() const { return sheet_; }

  bool visible = true;
  // Fermo sul fotogramma 0 della riga: serve a chi disegna sopra lo sprite in punti fissi.
  bool still = false;

 private:
  const gen::img::Animation* animation(const char* name) const;

  const gen::img::Image* sheet_ = nullptr;
  int x_ = 0;  // piedi
  int y_ = 0;
  Facing facing_ = Facing::Down;
  bool walking_ = false;
  uint32_t ticks_ = 0;
};

}  // namespace engine
