#pragma once

#include <cstdint>

#include "../generated/maps.h"
#include "actor.h"
#include "choice_menu.h"
#include "dialog_box.h"
#include "scene.h"

namespace engine {

// Esplorazione di una stanza di Tiled: tile, collisioni, NPC, uscite, interazioni.
// Gli script e i flag li decide il gioco, ridefinendo on_script() e condition().
class RoomScene : public Scene {
 public:
  static constexpr int kMaxNpcs = 6;
  static constexpr int kSpeed = 3;  // px per tick

  RoomScene(SceneManager& scenes, const gen::img::Image& player);

  // Prima stanza, senza dissolvenza: da chiamare prima di SceneManager::start().
  bool start_in(const char* room, const char* spawn);
  // Cambio stanza con dissolvenza.
  bool go_to(const char* room, const char* spawn);

  void say(const DialogBox::Line& line);
  void ask(const char* const* options, int count, bool force_bottom = false);
  DialogBox& dialog() { return dialog_; }
  const DialogBox& dialog() const { return dialog_; }
  const ChoiceMenu& choice_menu() const { return choice_; }
  // "tommi" è il giocatore, gli altri nomi sono gli NPC della stanza (proprietà actor in Tiled).
  Actor* find_actor(const char* name);
  const gen::map::Room* room() const { return room_; }
  Actor& player() { return player_; }

  void enter() override;
  void update(const Input& input) override;
  void draw(Canvas& canvas) override;

 protected:
  virtual void on_script(const char* script) { (void)script; }
  virtual bool condition(const char* flag) const {
    (void)flag;
    return true;
  }
  // Mentre è true il giocatore non si muove (script in corso, menu…).
  virtual bool busy() const { return dialog_.is_open() || choice_.is_open(); }
  bool changing_room() const { return scenes_.transitioning(); }
  void switch_scene(Scene* scene) { scenes_.change(scene); }
  virtual void on_room_entered(const char* room, const char* spawn) {
    (void)room;
    (void)spawn;
  }
  // Dettagli dell’ambiente fra tile di base e personaggi.
  virtual void draw_background(engine::Canvas& canvas) { (void)canvas; }
  // Disegnato sopra la stanza e sotto dialoghi e scelte.
  virtual void draw_overlay(Canvas& canvas) { (void)canvas; }

 private:
  struct Npc {
    Actor actor;
    const gen::map::Object* object;
  };

  bool load(const char* room, const char* spawn);
  bool visible(const gen::map::Object& o) const;
  bool blocked(int x, int y) const;
  void move_player(const Input& input);
  void interact();
  void check_exits_and_triggers();
  void draw_layer(Canvas& canvas, const uint8_t* layer) const;

  SceneManager& scenes_;
  const gen::map::Room* room_ = nullptr;
  const char* pending_room_ = nullptr;
  const char* pending_spawn_ = nullptr;

  Actor player_;
  Npc npcs_[kMaxNpcs];
  int npc_count_ = 0;

  uint32_t triggers_inside_ = 0;  // un bit per oggetto della stanza
  uint32_t triggers_fired_ = 0;   // trigger "once" già scattati in questa visita
  DialogBox dialog_;
  ChoiceMenu choice_;
};

}  // namespace engine
