#pragma once

#include <cstdint>

#include "story_room.h"

namespace game {

// Dopo la storia il gatto resta sullo schermo: due occhi nel buio (STORIA §11).
// Menu e battute sono script (story/companion.story); occhi, umori e sonno sono qui.
class CompanionRoom : public StoryRoom {
 public:
  enum class Mood : uint8_t { Idle, Curious, Happy, Content, Sleepy, Asleep, Startled, Rain, Kiss };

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
  void draw_eye(engine::Canvas& canvas, int cx, int cy, bool left) const;

  StoryRoom& story_;
  Mood mood_ = Mood::Idle;
  int mood_ticks_ = 0;
  int blink_in_ = 90;
  int blink_ticks_ = 0;
  int look_ = 0;
  int look_in_ = 120;
  uint32_t idle_ticks_ = 0;
  uint32_t chatter_in_ = 0;
  uint32_t ticks_ = 0;
  uint32_t random_ = 0x2545F491u;
  int line_count_ = 0;
  bool chatter_pending_ = false;
};

}  // namespace game
