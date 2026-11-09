#pragma once

#include <cstdint>

#include "../engine/canvas.h"
#include "../engine/game_state.h"

namespace game {

class ObserverEffects {
 public:
  static constexpr int kPipeRows = 4;
  static constexpr int kPipeCols = 4;
  static constexpr int kPipeX = 32;
  static constexpr int kPipeY = 128;
  // Lampi del led di NAYRU: il mana bagna al massimo tante piastrelle, la prima compresa.
  static constexpr int kReach = 9;

  void reset(bool solved, bool exited);
  // Legge le rotazioni della griglia dai contatori pipe_R_C del salvataggio.
  void set_pipes(const engine::GameState& state);
  void update();
  void reveal();
  void close_eye();
  bool eye_closed() const;
  // Il mana arriva all'occhio senza perdite, lontano da DIN e entro i lampi: è la soluzione.
  bool mana_flowing() const { return flowing_; }
  // Bagnata solo a griglia risolta: prima non c'è nessuna spia.
  bool pipe_lit(int row, int col) const { return flowing_ && lit_[row * kPipeCols + col]; }
  bool nayru_led_on() const;
  // Aperture della piastrella dopo le rotazioni: 1 nord, 2 est, 4 sud, 8 ovest.
  uint8_t pipe_openings(int row, int col) const { return pipes_[row * kPipeCols + col]; }
  void draw_background(engine::Canvas& canvas) const;
  void draw_objects(engine::Canvas& canvas, int min_y, int max_y) const;

 private:
  void draw_eye(engine::Canvas& canvas) const;
  void draw_pipes(engine::Canvas& canvas) const;
  bool powered() const { return flowing_ || solved_; }
  int aperture() const;

  uint32_t ticks_ = 0;
  bool solved_ = false;
  bool closing_ = false;
  int reveal_ticks_ = 0;
  int close_ticks_ = 0;
  int close_from_ = 24;
  uint8_t pipes_[kPipeRows * kPipeCols] = {};
  bool lit_[kPipeRows * kPipeCols] = {};
  uint8_t depth_[kPipeRows * kPipeCols] = {};
  bool flowing_ = false;
  bool pipes_known_ = false;
  int flow_ticks_ = 0;
};

}  // namespace game
