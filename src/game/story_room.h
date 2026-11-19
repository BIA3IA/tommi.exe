#pragma once

#include <cstdint>

#include "../engine/game_state.h"
#include "../engine/save.h"
#include "../engine/room_scene.h"
#include "../engine/script_vm.h"
#include "../engine/synth.h"
#include "library_magic.h"
#include "object_barks.h"
#include "observer_effects.h"
#include "pause_menu.h"
#include "side_scene.h"
#include "station_effects.h"

namespace game {

struct AulaState;
class DrawingScene;

// La cornice di una battuta dello script: chi parla, o una parola chiave; Narrator per tutto il resto.
engine::DialogBox::Frame dialogue_frame(const engine::ScriptSpeaker* speaker, const char* text);

// La stanza esplorabile collegata alla storia: gli script di story/ decidono cosa succede.
class StoryRoom : public engine::RoomScene, private engine::ScriptHost {
 public:
  StoryRoom(engine::SceneManager& scenes, engine::GameState& state, engine::Synth& synth);

  // Il comando "room" degli script nasconderebbe RoomScene::room().
  using RoomScene::room;

  bool run(const char* label);
  // Le scene aperte dagli script con "special name_entry" e "special birthday".
  void set_side_scenes(SideScene* name_entry, SideScene* birthday) {
    name_entry_ = name_entry;
    birthday_ = birthday;
  }
  // Dove va "special companion" alla fine della storia.
  void set_companion(engine::Scene* companion) { companion_ = companion; }
  void set_drawing_scene(DrawingScene* drawing) { drawing_ = drawing; }
  bool script_running() const { return vm_.running(); }

  void enter() override;
  void update(const engine::Input& input) override;
  void draw(engine::Canvas& canvas) override;
  bool paused() const { return pause_.is_open(); }

 protected:
  void on_script(const char* script) override;
  bool condition(const char* flag) const override;
  bool busy() const override;
  void draw_background(engine::Canvas& canvas) override;
  void draw_objects(engine::Canvas& canvas, int min_y, int max_y) override;
  void draw_actor_overlay(engine::Canvas& canvas, const engine::Actor& actor) override;
  void draw_overlay(engine::Canvas& canvas) override;
  void on_room_entered(const char* room, const char* spawn) override;
  const char* follower(const char* room) const override;
  const char* follower_script() const override;
  // Protetto e non privato: i test lo chiamano senza dover scrivere uno script apposta.
  void walk_to(const char* actor, const char* spawn) override;
  // Per i "special" che conosce solo una sottoclasse; true se gestito.
  virtual bool handle_special(const char* name) {
    (void)name;
    return false;
  }
  engine::GameState& state() { return state_; }
  engine::Synth& synth() { return synth_; }
  void save();
  // Chiude il menu aperto e ferma lo script che lo aveva chiesto.
  void cancel_choice();
  void toggle_sound();
  void apply_sound_setting();

 private:
  enum class Waiting : uint8_t { Nothing, Dialogue, Choice, Timer, Fade, Room, Side, StationTrain, Walk };

  void dialogue(const engine::ScriptSpeaker* speaker, const char* expression, const char* text) override;
  void choice(const engine::ScriptChoice* options, uint16_t count) override;
  void wait(uint16_t milliseconds) override;
  void fade(bool fade_in) override;
  void room(const char* room, const char* spawn) override;
  void move_to(const char* actor, const char* spawn) override;
  void move_by(const char* actor, int16_t dx, int16_t dy) override;
  void face(const char* actor, uint16_t direction) override;
  void show_actor(const char* actor) override;
  void hide_actor(const char* actor) override;
  void show_image(const char* image, int16_t x, int16_t y) override;
  void hide_image() override;
  void music(const char* music) override;
  void sfx(const char* sound) override;
  void led(uint8_t red, uint8_t green, uint8_t blue) override;
  void checkpoint() override;
  void special(const char* scene) override;
  bool action_done() const override;
  uint16_t choice_result() const override;
  void error(const char* message, uint16_t offset) override;

  void apply_music();
  void set_led_color(uint32_t rgb);
  void draw_led_indicator(engine::Canvas& canvas);
  void draw_heart(engine::Canvas& canvas);
  void draw_cat_purr(engine::Canvas& canvas);
  bool face_in_background() const;
  void draw_cat_eyes(engine::Canvas& canvas) const;
  void play_voice();
  void play_menu_sounds();
  void face_after_approach();
  // Un mazzo di battute numerate: si pescano senza ripetizioni finché non sono uscite tutte.
  struct LineDeck {
    int count = 0;
    uint32_t used = 0;
    int last = -1;
  };
  int pick_from(LineDeck& deck, int count);
  void pick_cat_pet_line(bool with_purr);
  const gen::map::Object* bia_spot() const;
  // L'attore della mappa che parla con questo script, se è un personaggio.
  const char* npc_for(const char* script) const;
  AulaState aula_state() const;
  // Un'immagine o il muso del gatto: il riquadro dei dialoghi resta in basso per non coprirli.
  bool picture_shown() const { return image_ || cat_eyes_ != CatEyes::None; }

  enum class VisualRoom { None, Hub, Library, Aula, Station, Observer };
  VisualRoom visual_room_ = VisualRoom::None;
  StationEffects station_effects_;
  ObserverEffects observer_effects_;
  LibraryMagic library_magic_;
  const engine::Music* desired_music_ = nullptr;
  bool music_pending_ = false;
  uint32_t led_rgb_ = 0;
  bool led_override_ = false;
  ObjectBarks object_barks_;
  PauseMenu pause_;
  bool sound_initialized_ = false;
  bool applied_muted_ = false;
  engine::GameState& state_;
  engine::SavePoint where_;
  engine::Synth& synth_;
  engine::ScriptVM vm_;
  SideScene* name_entry_ = nullptr;
  SideScene* birthday_ = nullptr;
  SideScene* side_ = nullptr;
  DrawingScene* drawing_ = nullptr;
  engine::Scene* companion_ = nullptr;
  const engine::Voice* voice_ = nullptr;
  int letters_ = 0;
  int last_selected_ = 0;
  Waiting waiting_ = Waiting::Nothing;
  int timer_ticks_ = 0;
  int heart_ticks_ = 0;
  const char* heart_actor_ = nullptr;
  LineDeck cat_pets_;
  LineDeck cat_talks_;
  uint32_t random_ = 0;
  char pending_label_[32] = {};
  // L'oggetto che ha avviato lo script in corso: la sua narrazione prende la sua cornice.
  const char* object_script_ = nullptr;
  // Il personaggio a cui si sta parlando: le sue scelte vestono la sua cornice, qualunque battuta venga prima.
  const char* talker_ = nullptr;
  // Altrimenti una scelta prende la cornice dell'ultima battuta dello stesso script; senza battute, quella del narratore.
  bool spoke_ = false;
  // Stanza in cui Bia si è fermata a fare le sue cose; nullptr se segue Tommi.
  const char* stay_room_ = nullptr;
  const char* approach_walker_ = nullptr;
  const char* approach_target_ = nullptr;
  int cat_purr_ticks_ = 0;
  // HUB: orologio delle luci dell'albero, l'anello nello specchio (0..256) e il riflesso di Halloween.
  uint32_t hub_ticks_ = 0;
  int ring_level_ = 0;
  int ring_step_ = 0;
  bool mirror_halloween_ = false;
  int fade_level_ = 256;  // 0 nero, 256 nessuna dissolvenza
  int fade_step_ = 0;
  uint16_t choice_index_[engine::ChoiceMenu::kMaxOptions] = {};
  const gen::img::Image* image_ = nullptr;
  // Il muso del gatto sopra il riquadro in basso: nel buio del prologo e del finale, e nell'osservatore.
  enum class CatEyes : uint8_t { None, Open, Half };
  CatEyes cat_eyes_ = CatEyes::None;
  int image_x_ = 0;
  int image_y_ = 0;
};

}  // namespace game
