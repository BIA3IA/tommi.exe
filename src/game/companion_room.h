#pragma once

#include <cstdint>

#include "story_room.h"

namespace game {

// Dopo la storia il gatto resta sullo schermo: due occhi nel buio (STORIA §11).
// Menu e battute sono script (story/companion.story); occhi, umori e sonno sono qui.
class CompanionRoom : public StoryRoom {
 public:
  enum class Mood : uint8_t { Idle, Curious, Happy, Content, Sleepy, Asleep, Startled, Rain, Kiss, SlowBlink, Rainbow,
                            LookAround, Fly };

  // B premuto tante volte in fretta: il compleanno di Tommi è il 17.
  static constexpr int kEggPresses = 17;
  static constexpr int kEggWindow = 30 * 5;
  static constexpr int kEggTicks = 90;
  // Lasciato solo non dorme subito: si guarda in giro, insegue moscerini, sonnecchia.
  // Il sonno vero, con lo schermo abbassato, arriva solo dopo dieci minuti.
  static constexpr uint32_t kSleepyAfter = 30 * 480;
  static constexpr uint32_t kAsleepAfter = 30 * 600;
  static constexpr int kFlyTicks = 150;

  CompanionRoom(engine::SceneManager& scenes, engine::GameState& state, engine::Synth& synth, StoryRoom& story);

  void enter() override;
  void update(const engine::Input& input) override;

  Mood mood() const { return mood_; }

 protected:
  bool handle_special(const char* name) override;
  void draw_overlay(engine::Canvas& canvas) override;

 private:
  void set_mood(Mood mood, int ticks);
  void update_sleep();
  void react(const engine::Input& input);
  void start_chatter();
  void replay();
  void visit();
  void pet();
  void follow_finger(const engine::Input& input);
  void count_presses(const engine::Input& input);
  int egg_step() const;
  void start_activity();
  void fly_position(int& x, int& y) const;
  // Pesca da un mazzo senza ripetizioni: rimescola solo quando le ha usate tutte.
  static constexpr int kMaxDeck = 64;
  int draw_from(uint64_t& used, int count);  // 0 fuori dall'easter egg, poi fino a metà kEggTicks e indietro
  void draw_eye(engine::Canvas& canvas, int cx, int cy, bool left) const;

  StoryRoom& story_;
  Mood mood_ = Mood::Idle;
  int mood_ticks_ = 0;
  int blink_in_ = 90;
  int blink_ticks_ = 0;
  int look_ = 0;
  int look_y_ = 0;
  int look_in_ = 120;
  int rub_ = 0;  // quanto si è mosso il dito sugli occhi da quando è appoggiato
  int last_x_ = -1;
  int last_y_ = -1;
  int b_presses_ = 0;
  uint32_t b_since_ = 0;
  int held_ticks_ = 0;  // da quanto il dito è appoggiato
  bool egg_pending_ = false;
  uint32_t idle_ticks_ = 0;
  uint32_t chatter_in_ = 0;
  uint32_t ticks_ = 0;
  uint32_t random_ = 0x2545F491u;
  int line_count_ = 0;
  int egg_count_ = 0;
  uint64_t lines_used_ = 0;
  uint64_t eggs_used_ = 0;
  int activity_in_ = 30 * 8;
  bool fly_from_left_ = true;
  bool chatter_pending_ = false;
};

}  // namespace game
