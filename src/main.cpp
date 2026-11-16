#include "engine/color.h"
#include "engine/dialog_box.h"
#include "engine/font.h"
#include "engine/game_loop.h"
#include "engine/game_state.h"
#include "engine/save.h"
#include "engine/synth.h"
#include "game/birthday_scene.h"
#include "game/companion_room.h"
#include "game/drawing_scene.h"
#include "game/name_entry_scene.h"
#include "game/story_room.h"
#include "platform/platform.h"

namespace {

using engine::Canvas;
using gen::story::Flag;

engine::GameLoop app;
engine::GameState state;
engine::Synth synth;

void draw_centered(Canvas& c, const char* text, int y, int scale, uint16_t color) {
  engine::Font::draw_centered(c, 0, Canvas::kWidth, y, text, color, scale);
}

// Lo stesso ciclo arancione-viola degli occhi del gatto.
uint16_t title_tint(int ticks) {
  using engine::DialogBox;
  const int phase = ticks % DialogBox::kCatTintTicks;
  const int step = phase < DialogBox::kCatTintTicks / 2 ? phase : DialogBox::kCatTintTicks - phase;
  return engine::mix565(DialogBox::kCatOrange, DialogBox::kCatPurple, step, DialogBox::kCatTintTicks / 2);
}

class TitleScene : public engine::Scene {
 public:
  engine::Scene* next = nullptr;

  void update(const engine::Input& input) override {
    ++blink_;
    int x = 0, y = 0;
    if (input.pressed(platform::BTN_A) || input.clicked(x, y)) app.scenes().change(next);
  }
  void draw(Canvas& c) override {
    c.fill(TFT_BLACK);
    const uint16_t tint = title_tint(blink_);
    draw_centered(c, "tommi.exe", 120, 4, tint);
    if ((blink_ / 15) % 2 == 0) draw_centered(c, "tocca / premi A", 190, 2, tint);
  }

 private:
  int blink_ = 0;
};

TitleScene title;
game::StoryRoom room(app.scenes(), state, synth);
game::NameEntryScene name_entry(app.scenes(), state, synth);
game::BirthdayScene birthday(app.scenes());
game::DrawingScene drawing(app.scenes(), state);
game::CompanionRoom companion(app.scenes(), state, synth, room);

}  // namespace

void setup() {
  platform::init();
  if (!app.begin()) {
    platform::log("ERRORE: memoria insufficiente per le fasce dello schermo");
    while (true) {
    }
  }
  room.set_side_scenes(&name_entry, &birthday);
  room.set_companion(&companion);
  room.set_drawing_scene(&drawing);
  companion.set_drawing_scene(&drawing);
  companion.set_side_scenes(&name_entry, &birthday);
  if (!synth.begin()) platform::log("audio non disponibile: si gioca senza suoni");
  // Con un salvataggio valido si riprende da lì; altrimenti si parte dal prologo.
  // Nel simulatore --fresh ignora il salvataggio senza cancellarlo.
  // Dopo il finale la console si accende direttamente sul gatto, a meno che si stia rigiocando.
  engine::SavePoint where;
  title.next = &room;
  if (engine::load_game(state, where) && room.start_in(where.room, where.spawn)) {
    if (state.flag(Flag::F_companion_unlocked) && !state.flag(Flag::F_replay_active)) title.next = &companion;
  } else {
    state = engine::GameState();
    room.start_in("VOID", "center");
    room.run("boot");
  }
  synth.set_muted(state.flag(Flag::F_audio_muted));
  app.scenes().start(&title);
}

void loop() { app.step(); }
