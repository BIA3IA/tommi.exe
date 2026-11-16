#pragma once

#include "../engine/choice_menu.h"
#include "../engine/game_state.h"

namespace game {

class PauseMenu {
 public:
  enum class Action { None, Resume, ToggleSound, Sleep, Draw };

  void open(const engine::GameState& state);
  Action update(const engine::Input& input, const engine::GameState& state);
  void draw(engine::Canvas& canvas) const;
  bool is_open() const { return page_ != Page::Closed; }

 private:
  enum class Page { Closed, Main, Items, Item, Sleep };
  void show_items(const engine::GameState& state);
  void ask_sleep();

  Page page_ = Page::Closed;
  engine::ChoiceMenu choices_;
  int items_[engine::ChoiceMenu::kMaxOptions] = {};
  int count_ = 0;
  int selected_item_ = 0;
};

}  // namespace game
