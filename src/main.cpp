#include <cstring>

#include "engine/font.h"
#include "engine/game_loop.h"
#include "engine/game_state.h"
#include "engine/save.h"
#include "engine/synth.h"
#include "game/birthday_scene.h"
#include "game/companion_room.h"
#include "game/name_entry_scene.h"
#include "game/story_room.h"
#include "platform/platform.h"

namespace {

using engine::Canvas;

engine::GameLoop app;
engine::GameState state;
engine::Synth synth;

bool flag(const char* name) {
  for (std::size_t i = 0; i < gen::story::kFlagCount; ++i) {
    if (std::strcmp(gen::story::kFlagNames[i].name, name) == 0) return state.flags[gen::story::kFlagNames[i].id];
  }
  return false;
}

void draw_centered(Canvas& c, const char* text, int y, int scale) {
  const int w = engine::Font::text_width(text) * scale;
  engine::Font::draw_text(c, (Canvas::kWidth - w) / 2, y, text, TFT_WHITE, scale);
}

// Provvisoria: il gioco vero partirà direttamente dal prologo (o dal salvataggio, M5).
class TitleScene : public engine::Scene {
 public:
  engine::Scene* next = nullptr;

  void update(const engine::Input& input) override {
    ++blink_;
    if (input.pressed(platform::BTN_A)) app.scenes().change(next);
  }
  void draw(Canvas& c) override {
    c.fill(TFT_BLACK);
    draw_centered(c, "tommi.exe", 120, 4);
    if ((blink_ / 15) % 2 == 0) draw_centered(c, "premi A", 190, 2);
  }

 private:
  int blink_ = 0;
};

TitleScene title;
game::StoryRoom room(app.scenes(), state, synth);
game::NameEntryScene name_entry(app.scenes(), state, synth);
game::BirthdayScene birthday(app.scenes());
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
  companion.set_side_scenes(&name_entry, &birthday);
  if (!synth.begin()) platform::log("audio non disponibile: si gioca senza suoni");
  // Con un salvataggio valido si riprende da lì; altrimenti si parte dal prologo.
  // Nel simulatore --fresh ignora il salvataggio senza cancellarlo.
  // Dopo il finale la console si accende direttamente sul gatto, a meno che si stia rigiocando.
  engine::SavePoint where;
  title.next = &room;
  if (engine::load_game(state, where) && room.start_in(where.room, where.spawn)) {
    if (flag("companion_unlocked") && !flag("replay_active")) title.next = &companion;
  } else {
    state = engine::GameState();
    room.start_in("VOID", "center");
    room.run("boot");
  }
  synth.set_muted(flag("audio_muted"));
  app.set_show_stats(true);
  app.scenes().start(&title);
}

void loop() { app.step(); }
