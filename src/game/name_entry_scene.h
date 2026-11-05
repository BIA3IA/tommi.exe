#pragma once

#include <cstdint>

#include "../engine/game_state.h"
#include "../engine/synth.h"
#include "side_scene.h"

namespace game {

// La tastiera con cui Tommi dà il nome al gatto (STORIA §9). Scrive in state.cat_name;
// confermare e salvare spetta allo script, che subito dopo mostra l'anteprima.
class NameEntryScene : public SideScene {
 public:
  static constexpr int kMaxLength = 10;

  struct Key {
    const char* label;
    char value;  // 0 per i tasti speciali
    uint8_t row;
    uint8_t col;
    uint8_t width;
  };

  NameEntryScene(engine::SceneManager& scenes, engine::GameState& state, engine::Synth& synth);

  // Apre la tastiera e, finito, torna a `back`. Il testo parte da quello già in cat_name.
  void open(engine::Scene* back) override;
  bool finished() const override { return finished_; }

  void enter() override;
  void update(const engine::Input& input) override;
  void draw(engine::Canvas& canvas) override;

  // Toglie gli spazi in testa e in coda; false se il nome non è accettabile.
  static bool normalize(char* name);

 private:
  void press(const Key& key);
  void move(int dx, int dy);
  const Key& selected() const;

  engine::SceneManager& scenes_;
  engine::GameState& state_;
  engine::Synth& synth_;
  engine::Scene* back_ = nullptr;
  char text_[kMaxLength + 1] = {};
  int length_ = 0;
  int key_ = 0;
  bool finished_ = true;
  uint32_t ticks_ = 0;
};

}  // namespace game
