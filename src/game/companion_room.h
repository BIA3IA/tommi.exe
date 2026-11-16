#pragma once

#include <cstdint>

#include "story_room.h"

namespace game {

// Dopo la storia il gatto resta sullo schermo: occhi e naso nel buio.
// Menu e battute sono script (story/companion.story); occhi, umori e sonno sono qui.
class CompanionRoom : public StoryRoom {
 public:
  enum class Mood : uint8_t { Idle, Curious, Happy, Content, Sleepy, Asleep, Startled, Rain, Kiss, SlowBlink, Rainbow,
                            LookAround, Fly, Dizzy, Wink, Grumpy };

  // La freccia giù premuta tante volte in fretta: il compleanno di Tommi è il 17.
  static constexpr int kEggPresses = 17;
  static constexpr int kEggWindow = 30 * 10;
  static constexpr int kEggTicks = engine::DialogBox::kCatTintTicks;
  // Lasciato solo non dorme subito: si guarda in giro, insegue moscerini, sonnecchia.
  // Il sonno vero, con lo schermo abbassato, arriva solo dopo dieci minuti.
  static constexpr uint32_t kSleepyAfter = 30 * 480;
  static constexpr uint32_t kAsleepAfter = 30 * 600;
  static constexpr int kFlyTicks = 150;
  // Farlo girare (dito in cerchio o frecce in giro, due volte) gli dà gli occhi a spirale.
  static constexpr int kDizzyTicks = 120;
  static constexpr int kSpinSteps = 8;
  // Troppi tocchi in poco tempo e si imbroncia.
  static constexpr int kGrumpyTaps = 8;
  static constexpr int kTapWindow = 30 * 3;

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
  bool follow_finger(const engine::Input& input, bool gestures_allowed);
  void count_presses(const engine::Input& input);
  void count_spin(int direction);
  void get_dizzy();
  void count_tap();
  void say_from(const char* prefix, int count, uint64_t& used);
  int egg_step() const;
  void start_activity();
  void fly_position(int& x, int& y) const;
  int face_target() const;
  void slide_face();
  // Pesca da un mazzo senza ripetizioni: rimescola solo quando le ha usate tutte.
  static constexpr int kMaxDeck = 64;
  int draw_from(uint64_t& used, int count);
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
  enum class Gesture : uint8_t { Tracking, Pet, Spin, Consumed };
  Gesture gesture_ = Gesture::Tracking;
  int min_x_ = 0, max_x_ = 0, min_y_ = 0, max_y_ = 0;
  int stroke_axis_ = 0;
  int stroke_peak_ = 0;
  int stroke_sign_ = 0;
  int stroke_reversals_ = 0;
  bool finger_angle_valid_ = false;
  int down_presses_ = 0;
  uint32_t down_since_ = 0;
  int held_ticks_ = 0;  // da quanto il dito è appoggiato
  float finger_turn_ = 0;  // radianti percorsi dal dito attorno al centro dello schermo
  float finger_angle_ = 0;
  int last_dir_ = -1;
  int dir_sign_ = 0;
  int dir_steps_ = 0;
  uint32_t dir_at_ = 0;
  int taps_ = 0;
  uint32_t taps_since_ = 0;
  bool grumpy_pending_ = false;
  bool egg_pending_ = false;
  bool egg_dialogue_pending_ = false;
  uint32_t idle_ticks_ = 0;
  uint32_t chatter_in_ = 0;
  uint32_t ticks_ = 0;
  uint32_t random_ = 0x2545F491u;
  int line_count_ = 0;
  int egg_count_ = 0;
  int dizzy_count_ = 0;
  int grumpy_count_ = 0;
  int pet_count_ = 0;
  uint64_t lines_used_ = 0;
  uint64_t eggs_used_ = 0;
  uint64_t dizzy_used_ = 0;
  uint64_t grumpy_used_ = 0;
  int activity_in_ = 30 * 8;
  bool fly_from_left_ = true;
  bool chatter_pending_ = false;
  // Il muso si sposta per lasciare spazio al riquadro dei dialoghi: y del centro degli occhi.
  int face_y_ = 0;
  int slide_from_ = 0;
  int slide_to_ = 0;
  int slide_tick_ = 0;
};

}  // namespace game
