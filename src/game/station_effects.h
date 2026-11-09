#pragma once

#include <cstdint>

#include "../engine/canvas.h"

namespace game {

class StationEffects {
 public:
  void reset(bool solved);
  void solve();
  // Kuromi aspetta sul tavolino finché non si torna a prenderla.
  void set_kuromi_waiting(bool waiting) { kuromi_waiting_ = waiting; }
  // Passi in avanti delle lancette (i contatori clock_left/middle/right), da 0 a 11.
  void set_clocks(uint8_t left, uint8_t middle, uint8_t right);
  // Ora sul quadrante (0 = dodici) dell'orologio 0, 1 o 2 dopo `steps` passi: la stessa che legge lo script.
  static int clock_hour(int clock, int steps);
  // La pozzanghera sotto l'orologio di destra mostra, capovolta, l'ora che lui crede giusta:
  // deve combaciare con la soluzione in station.story.
  static constexpr int kPuddleHour = 8;
  static constexpr int kPuddleX = 368;
  static constexpr int kPuddleY = 117;
  void update();
  void start_train();
  bool train_ready() const;
  void draw_background(engine::Canvas& canvas) const;
  void draw_objects(engine::Canvas& canvas, int min_y, int max_y) const;
  void draw_foreground(engine::Canvas& canvas) const;

 private:
  uint32_t ticks_ = 0;
  uint16_t clearing_ticks_ = 0;
  uint16_t train_ticks_ = 0;
  bool solved_ = false;
  bool train_started_ = false;
  bool kuromi_waiting_ = false;
  uint8_t clock_steps_[3] = {};
};

}  // namespace game
