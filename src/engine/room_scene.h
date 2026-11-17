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
  // Passi di Tommi fra lui e chi lo segue: abbastanza vicino da potersi girare e parlarle.
  static constexpr int kTrail = 10;

  RoomScene(SceneManager& scenes, const gen::img::Image& player);

  // Prima stanza, senza dissolvenza: da chiamare prima di SceneManager::start().
  bool start_in(const char* room, const char* spawn);
  // Cambio stanza con dissolvenza.
  bool go_to(const char* room, const char* spawn);

  void say(const DialogBox::Line& line);
  void ask(const char* const* options, int count, bool force_bottom = false,
           DialogBox::Frame frame = DialogBox::Frame::Plain, const DialogBox::FrameStyle* style = nullptr);
  DialogBox& dialog() { return dialog_; }
  const DialogBox& dialog() const { return dialog_; }
  const ChoiceMenu& choice_menu() const { return choice_; }
  void close_choice() { choice_.close(); }
  // "tommi" è il giocatore, gli altri nomi sono gli NPC della stanza (proprietà actor in Tiled).
  Actor* find_actor(const char* name);
  const gen::map::Room* room() const { return room_; }
  Actor& player() { return player_; }
  const gen::map::Object* find_spawn(const char* name) const;
  // Cammina fino a (x, y) rispettando muri e mobili; rifiuta un arrivo irraggiungibile.
  bool walk(const char* actor, int x, int y);
  // true finché una camminata chiesta con walk() non è arrivata.
  bool walking() const;
  // Da chiamare quando cambia la risposta di follower(): chi smette di seguire resta dov'è.
  void refresh_follower();
  // Chi segue Tommi resta fuori per qualche tick, poi entra dalla porta da cui è entrato lui
  // e lo raggiunge. Da chiamare appena entrati nella stanza.
  void follower_arrives_later(int ticks);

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
  // Attore che segue Tommi in questa stanza, o nullptr. Se la mappa ha già un NPC con quell'attore
  // lo si stacca dal suo posto e se ne tiene lo script; altrimenti arriva da solo.
  virtual const char* follower(const char* room) const {
    (void)room;
    return nullptr;
  }
  // Script di chi segue Tommi in una stanza che non ha un suo NPC da cui prenderlo.
  virtual const char* follower_script() const { return nullptr; }
  virtual void on_room_entered(const char* room, const char* spawn) {
    (void)room;
    (void)spawn;
  }
  // Dettagli dell’ambiente fra tile di base e personaggi.
  virtual void draw_background(engine::Canvas& canvas) { (void)canvas; }
  // Mobili con base nell'intervallo [min_y, max_y), intercalati ai piedi degli attori.
  virtual void draw_objects(Canvas& canvas, int min_y, int max_y) {
    (void)canvas;
    (void)min_y;
    (void)max_y;
  }
  // Dettagli del personaggio, coperti dagli stessi mobili che coprono il corpo.
  virtual void draw_actor_overlay(Canvas& canvas, const Actor& actor) { (void)canvas; (void)actor; }
  // Disegnato sopra la stanza e sotto dialoghi e scelte.
  virtual void draw_overlay(Canvas& canvas) { (void)canvas; }

 private:
  enum class Walk : uint8_t { None, Script, Wander, Chase };
  struct Walker {
    Walk mode = Walk::None;
    int16_t x = 0;  // arrivo
    int16_t y = 0;
    int16_t leg_x = 0;  // tappa corrente
    int16_t leg_y = 0;
  };
  struct Npc {
    Actor actor;
    const gen::map::Object* object = nullptr;  // nullptr: il compagno arrivato da un'altra stanza
    const char* name = "";
    // Chi segue (o ha seguito in questa visita) Tommi non dipende più da visible_if.
    bool companion = false;
    bool follows = false;
    Walker walk;
    uint16_t idle_ticks = 0;
  };
  struct Point {
    int16_t x = 0;
    int16_t y = 0;
  };

  bool load(const char* room, const char* spawn);
  bool visible(const gen::map::Object& o) const;
  bool blocked(int x, int y) const;
  // Passo laterale (±kSpeed o 0) verso un varco vicino quando (dx, dy) è bloccato.
  int nudge_toward_gap(int x, int y, int dx, int dy) const;
  bool map_free(int x0, int y0, int x1, int y1) const;
  bool walk_clear(const Actor& actor, int x, int y, int tx, int ty) const;
  bool others_clear(const Actor& actor, int x0, int y0, int x1, int y1) const;
  void next_leg(Walker& walker, const Actor& actor) const;
  bool shown(const Npc& npc) const;
  Npc* add_npc(const char* actor, const gen::map::Object* object);
  void start_following(int index);
  void place_behind_player(Actor& actor);
  void reset_trail();
  void update_follower();
  void record_step(bool advance);
  bool make_way(const Actor& a, int dx, int dy);
  void chase(Npc& f);
  void advance_walks(bool frozen);
  void pick_spot(Npc& npc);
  void move_player(const Input& input);
  void interact();
  void check_exits_and_triggers();
  void draw_layer(Canvas& canvas, const uint8_t* layer) const;

  SceneManager& scenes_;
  const gen::map::Room* room_ = nullptr;
  const char* pending_room_ = nullptr;
  const char* pending_spawn_ = nullptr;

  Actor player_;
  // Un posto in più per il compagno che arriva da un'altra stanza.
  Npc npcs_[kMaxNpcs + 1];
  int npc_count_ = 0;
  Walker player_walk_;

  int follower_ = -1;
  Point trail_[kTrail] = {};  // ultimi passi di Tommi, dal più vecchio
  int trail_count_ = 0;
  Point player_at_ = {};
  Point follow_target_ = {};
  Point follow_at_ = {};  // dove la si è lasciata: se non c'è più, l'ha spostata uno script
  uint32_t random_ = 1;
  Point arrival_ = {};  // dove è entrato Tommi
  int late_ticks_ = 0;

  uint64_t triggers_inside_ = 0;  // un bit per oggetto della stanza
  uint64_t triggers_fired_ = 0;   // trigger "once" già scattati in questa visita
  DialogBox dialog_;
  ChoiceMenu choice_;
};

}  // namespace engine
