#pragma once

#include <cstddef>
#include <cstdint>

#include "game_state.h"

namespace engine {

struct ScriptProgram {
  const uint16_t* code = nullptr;
  std::size_t code_size = 0;
  const char* const* strings = nullptr;
  std::size_t string_count = 0;
  const gen::story::LabelEntry* labels = nullptr;
  std::size_t label_count = 0;
  const gen::story::Speaker* speakers = nullptr;
  std::size_t speaker_count = 0;
  const gen::story::Item* items = nullptr;
  std::size_t item_count = 0;
  std::size_t flag_count = 0;
  std::size_t counter_count = 0;

  static ScriptProgram generated();
};

struct ScriptSpeaker {
  const char* name;
  const char* portrait;
  const char* voice;
  uint16_t speed;
  bool asterisk;
  bool show_name;
  int32_t led;
};

struct ScriptChoice {
  const char* text;
  uint16_t original_index;
};

class ScriptHost {
 public:
  virtual ~ScriptHost() = default;
  virtual void dialogue(const ScriptSpeaker* speaker, const char* expression, const char* text) = 0;
  virtual void choice(const ScriptChoice* options, uint16_t count) = 0;
  virtual void wait(uint16_t milliseconds) = 0;
  virtual void fade(bool fade_in) = 0;
  virtual void room(const char* room, const char* spawn) = 0;
  virtual void move_to(const char* actor, const char* spawn) = 0;
  virtual void move_by(const char* actor, int16_t dx, int16_t dy) = 0;
  // Chi non sa far camminare gli attori li sposta e basta.
  virtual void walk_to(const char* actor, const char* spawn) { move_to(actor, spawn); }
  virtual void face(const char* actor, uint16_t direction) = 0;
  virtual void show_actor(const char* actor) = 0;
  virtual void hide_actor(const char* actor) = 0;
  virtual void show_image(const char* image, int16_t x, int16_t y) = 0;
  virtual void hide_image() = 0;
  virtual void music(const char* music) = 0;
  virtual void sfx(const char* sound) = 0;
  virtual void led(uint8_t red, uint8_t green, uint8_t blue) = 0;
  virtual void give(const char* item, const char* image, const char* display_name) = 0;
  virtual void checkpoint() = 0;
  virtual void special(const char* scene) = 0;
  virtual bool action_done() const = 0;
  virtual uint16_t choice_result() const = 0;
  virtual void error(const char* message, uint16_t offset) = 0;
};

class ScriptVM {
 public:
  static constexpr std::size_t kStackDepth = 8;
  static constexpr std::size_t kInstructionsPerTick = 256;
  static constexpr uint16_t kMaxChoices = 4;

  ScriptVM(const ScriptProgram& program, GameState& state, ScriptHost& host);
  bool start(const char* label_name);
  bool start(int offset);
  void tick();
  bool running() const { return running_; }

 private:
  enum class Pending : uint8_t { None, Action, Choice };

  bool fail(const char* message);
  bool require(std::size_t words);
  bool target(uint16_t offset);
  bool flag(uint16_t id);
  bool counter(uint16_t id);
  bool string(uint16_t id, const char*& value);
  void stop();
  void open_choice();

  ScriptProgram program_;
  GameState& state_;
  ScriptHost& host_;
  std::size_t pc_ = 0;
  uint16_t instruction_ = 0;
  uint16_t stack_[kStackDepth] = {};
  std::size_t depth_ = 0;
  bool running_ = false;
  Pending pending_ = Pending::None;
  ScriptSpeaker speaker_ = {};
  ScriptChoice choices_[kMaxChoices] = {};
  uint16_t choice_targets_[kMaxChoices] = {};
  uint16_t choice_count_ = 0;
};

}  // namespace engine
