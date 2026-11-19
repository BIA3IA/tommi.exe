#pragma once

#include "../engine/choice_menu.h"
#include "../engine/game_state.h"
#include "postit.h"
#include "side_scene.h"

namespace game {

class DrawingScene : public SideScene {
 public:
  DrawingScene(engine::SceneManager& scenes, engine::GameState& state) : scenes_(scenes), state_(state) {}
  void open(engine::Scene* back) override;
  void open_new(engine::Scene* back);
  void open_present(engine::Scene* back, int slot);
  bool finished() const override { return finished_; }
  void update(const engine::Input& input) override;
  void draw(engine::Canvas& canvas) override;

 private:
  enum class Page { Gallery, Editor, Present, Question };
  enum class Question { Discard, Clear, Delete };
  void begin(engine::Scene* back);
  void select(int slot);
  void start_new();
  void finish();
  void leave();
  void ask(Question question);
  void save_note();
  void stroke(const engine::Input& input);
  struct Button {
    int x, y, width;
  };
  static constexpr int kButtons = 5;
  static constexpr int kNew = 2;  // in galleria A crea un foglio, come prima delle frecce
  Button button_at(int index) const;
  int button_count() const;
  void press(int index);
  void move_focus(const engine::Input& input);

  engine::SceneManager& scenes_;
  engine::GameState& state_;
  engine::Scene* back_ = nullptr;
  PostitAlbum album_;
  Postit note_;
  PostitAlbum::Status status_ = PostitAlbum::Status::Empty;
  engine::ChoiceMenu choices_;
  Page page_ = Page::Gallery;
  Question question_ = Question::Discard;
  int slot_ = 0;
  int focus_ = kNew;
  int last_x_ = -1, last_y_ = -1;
  bool contact_before_ = false;
  bool paper_gesture_ = false;
  bool eraser_ = false;
  bool dirty_ = false;
  bool quest_ = false;
  bool finished_ = true;
  const char* message_ = "";
};

}  // namespace game
