// Demo temporanea: sparisce quando arriva la storia (M4–M6).

#include <cstdio>
#include <cstring>

#include "engine/font.h"
#include "engine/game_loop.h"
#include "engine/room_scene.h"
#include "platform/platform.h"

namespace {

using engine::Canvas;

engine::GameLoop game;

void draw_centered(Canvas& c, const char* text, int y, int scale) {
  const int w = engine::Font::text_width(text) * scale;
  engine::Font::draw_text(c, (Canvas::kWidth - w) / 2, y, text, TFT_WHITE, scale);
}

class TitleScene : public engine::Scene {
 public:
  engine::Scene* next = nullptr;

  void enter() override { blink_ = 0; }
  void update(const engine::Input& input) override {
    ++blink_;
    if (input.pressed(platform::BTN_A)) game.scenes().change(next);
  }
  void draw(Canvas& c) override {
    c.fill(TFT_BLACK);
    draw_centered(c, "TOMMI.exe", 120, 4);
    if ((blink_ / 15) % 2 == 0) draw_centered(c, "premi A", 190, 2);
  }

 private:
  int blink_ = 0;
};

// Finché non c'è l'interprete degli script, ogni script mostra una battuta di prova.
class DemoRoom : public engine::RoomScene {
 public:
  DemoRoom() : RoomScene(game.scenes(), gen::img::sprites_tommi, &gen::img::sprites_cat) {}

 protected:
  void on_script(const char* script) override {
    engine::DialogBox::Line line;
    if (std::strcmp(script, "bia_hub") == 0) {
      line.text = "Oh, eccoti. Ciao amore! Vuoi un bacino?";
      line.portrait = &gen::img::portraits_bia_neutral;
    } else if (std::strcmp(script, "librarian_intro") == 0) {
      line.text = "Welcome to the Library of Names. Every name belongs to a book.";
      line.portrait = &gen::img::portraits_librarian_neutral;
    } else {
      std::snprintf(text_, sizeof(text_), "[script: %s]", script);
      line.text = text_;
      line.asterisk = false;
    }
    say(line);
  }

 private:
  char text_[64] = {};
};

TitleScene title;
DemoRoom room;

}  // namespace

void setup() {
  platform::init();
  if (!game.begin()) {
    platform::log("ERRORE: memoria insufficiente per le fasce dello schermo");
    while (true) {
    }
  }
  room.start_in("HUB", "start");
  title.next = &room;
  game.set_show_stats(true);
  game.scenes().start(&title);
}

void loop() { game.step(); }
