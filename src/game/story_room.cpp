#include "story_room.h"

#include "cat_face.h"
#include "drawing_scene.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <iterator>

#include "../engine/game_loop.h"
#include "../engine/image.h"
#include "../engine/random.h"
#include "../generated/audio.h"
#include "aula_scenery.h"
#include "bia_things.h"
#include "hub_scenery.h"
#include "library_scenery.h"
#include "object_frames.h"

namespace game {

namespace {

using gen::story::Counter;
using gen::story::Flag;

constexpr int kFadeStep = 32;  // 8 tick, come le dissolvenze tra scene
constexpr int kHeartTicks = 45;
constexpr int kCatPurrTicks = 30;
// Distanza fra Tommi e chi gli viene incontro: vicini, ma senza pestarsi.
constexpr int kBeside = 28;
// Quanto Bia resta indietro prima di uscire anche lei dalla porta: un attimo, non un'attesa.
constexpr int kBiaLateTicks = 24;
// Le battute di un mazzo si tengono in una maschera a 32 bit, contando anche le fusa.
constexpr int kMaxDeckLines = 32;
constexpr char kPetLinePrefix[] = "cat_pet_line_";
constexpr char kTalkLinePrefix[] = "cat_talk_line_";

bool has_label(const char* name) {
  for (std::size_t i = 0; i < gen::story::kLabelCount; ++i) {
    if (std::strcmp(gen::story::kLabels[i].name, name) == 0) return true;
  }
  return false;
}

bool word_in(const char* text, const char* word) {
  const auto lower = [](unsigned char c) { return c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c; };
  const auto letter = [&](unsigned char c) { return (lower(c) >= 'a' && lower(c) <= 'z') || c >= 128; };
  for (const char* at = text; *at; ++at) {
    if (at != text && letter(static_cast<unsigned char>(at[-1]))) continue;
    const char* a = at;
    const char* b = word;
    while (*a && *b && lower(static_cast<unsigned char>(*a)) == *b) {
      ++a;
      ++b;
    }
    if (!*b && !letter(static_cast<unsigned char>(*a))) return true;
  }
  return false;
}

}  // namespace

engine::DialogBox::Frame dialogue_frame(const engine::ScriptSpeaker* speaker, const char* text) {
  using Frame = engine::DialogBox::Frame;
  const char* voice = speaker && speaker->voice ? speaker->voice : "";
  if (std::strcmp(voice, "bia") == 0 &&
      (word_in(text, "mwah") || word_in(text, "muah") || word_in(text, "bacino") || word_in(text, "bacini") ||
       word_in(text, "bacio") || word_in(text, "baci") || std::strstr(text, "♡")))
    return Frame::Kiss;
  if (word_in(text, "mana")) return Frame::Mana;
  if (std::strcmp(voice, "clockkeeper") == 0) return Frame::Clockkeeper;
  if (word_in(text, "pioggia") || word_in(text, "piove")) return Frame::Rain;
  if (std::strcmp(voice, "cat") == 0) return Frame::Cat;
  if (std::strcmp(voice, "bia") == 0) return Frame::Bia;
  if (std::strcmp(voice, "librarian") == 0) return Frame::Librarian;
  if (std::strcmp(voice, "observer") == 0) return Frame::Observer;
  if (std::strcmp(voice, "system") == 0) return Frame::System;
  return Frame::Narrator;
}

namespace {

const gen::img::Image* portrait(const char* name, const char* expression) {
  if (!name) return nullptr;
  char path[48];
  std::snprintf(path, sizeof(path), "portraits/%s_%s", name, expression ? expression : "neutral");
  if (const auto* image = gen::img::find(path)) return image;
  std::snprintf(path, sizeof(path), "portraits/%s_neutral", name);
  return gen::img::find(path);
}

}  // namespace

StoryRoom::StoryRoom(engine::SceneManager& scenes, engine::GameState& state, engine::Synth& synth)
    : RoomScene(scenes, gen::img::sprites_tommi),
      state_(state),
      synth_(synth),
      vm_(engine::ScriptProgram::generated(), state, *this) {
  for (std::size_t i = 0; i < gen::story::kLabelCount; ++i) {
    const char* name = gen::story::kLabels[i].name;
    if (std::strncmp(name, kPetLinePrefix, sizeof(kPetLinePrefix) - 1) == 0) ++cat_pets_.count;
    if (std::strncmp(name, kTalkLinePrefix, sizeof(kTalkLinePrefix) - 1) == 0) ++cat_talks_.count;
  }
}

void StoryRoom::on_script(const char* script) {
  const char* variant = object_barks_.choose(script, state_);
  run(variant ? variant : script);
  // Il nome base, non la variante: la cornice è dell'oggetto, qualunque battuta esca.
  object_script_ = script;
  talker_ = npc_for(script);
}

const char* StoryRoom::npc_for(const char* script) const {
  const gen::map::Room* current = room();
  for (int i = 0; current && i < current->object_count; ++i) {
    const auto& o = current->objects[i];
    if (o.kind == gen::map::Kind::Npc && o.script && std::strcmp(o.script, script) == 0) return o.actor;
  }
  const char* talk = follower_script();
  return talk && std::strcmp(talk, script) == 0 ? "bia" : nullptr;
}

bool StoryRoom::run(const char* label) {
  object_script_ = nullptr;
  talker_ = nullptr;
  spoke_ = false;
  led(0, 0, 0);
  waiting_ = Waiting::Nothing;
  return vm_.start(label);
}

void StoryRoom::enter() {
  RoomScene::enter();
  sound_initialized_ = false;
  apply_sound_setting();
}

void StoryRoom::draw(engine::Canvas& canvas) {
  if (paused()) {
    pause_.draw(canvas);
    draw_led_indicator(canvas);
  } else RoomScene::draw(canvas);
}

void StoryRoom::apply_sound_setting() {
  const bool muted = state_.flag(Flag::F_audio_muted);
  if ((!sound_initialized_ || muted != applied_muted_) && synth_.set_muted(muted)) {
    applied_muted_ = muted;
    sound_initialized_ = true;
  }
}

void StoryRoom::toggle_sound() {
  bool& muted = state_.flag(Flag::F_audio_muted);
  muted = !muted;
  apply_sound_setting();
  // Cambiare audio conserva l'ultimo checkpoint, anche a metà dialogo o nel companion.
  engine::GameState saved;
  engine::SavePoint point;
  if (!engine::load_game(saved, point)) {
    platform::log("preferenza audio non salvata: checkpoint non disponibile");
    return;
  }
  saved.flag(Flag::F_audio_muted) = muted;
  if (!engine::save_game(saved, point)) platform::log("salvataggio audio non riuscito");
}

void StoryRoom::update(const engine::Input& input) {
  apply_sound_setting();
  apply_music();
  if (paused()) {
    const PauseMenu::Action action = pause_.update(input, state_);
    if (action == PauseMenu::Action::ToggleSound) {
      toggle_sound();
      pause_.open(state_);
    } else if (action == PauseMenu::Action::Draw && drawing_) {
      drawing_->open(this);
    } else if (action == PauseMenu::Action::Sleep) {
      platform::deep_sleep();
    }
    return;
  }
  // Il buio ospita prologo, finale e companion, che gestiscono i propri flussi.
  if (!changing_room() && room() && std::strcmp(room()->name, "VOID") != 0 &&
      input.pressed(platform::BTN_MENU)) {
    pause_.open(state_);
    return;
  }
  if (visual_room_ == VisualRoom::Station) station_effects_.update();
  if (visual_room_ == VisualRoom::Library) library_magic_.update();
  if (visual_room_ == VisualRoom::Observer) {
    observer_effects_.set_pipes(state_);
    observer_effects_.update();
  }
  if (visual_room_ == VisualRoom::Hub) {
    ++hub_ticks_;
    ring_level_ = std::clamp(ring_level_ + ring_step_, 0, 256);
    // A script finito niente resta appeso nello specchio, anche se una scena dimentica di chiudere.
    if (!vm_.running()) {
      mirror_halloween_ = false;
      if (ring_level_ > 0) ring_step_ = -6;
    }
  }
  RoomScene::update(input);
  face_after_approach();
  play_voice();
  play_menu_sounds();
  if (timer_ticks_ > 0) --timer_ticks_;
  if (heart_ticks_ > 0) --heart_ticks_;
  // Gli occhi restano chiusi per tutta la battuta, poi ancora un secondo.
  if (cat_purr_ticks_ > 0 && !dialog().is_open()) --cat_purr_ticks_;
  if (engine::Actor* cat = find_actor("cat")) cat->still = cat_purr_ticks_ > 0;
  if (fade_step_ != 0) {
    fade_level_ += fade_step_;
    if (fade_level_ <= 0 || fade_level_ >= 256) {
      fade_level_ = fade_level_ <= 0 ? 0 : 256;
      fade_step_ = 0;
    }
  }
  vm_.tick();
  if (!vm_.running()) object_script_ = nullptr;
  // Uno special non può saltare a un'etichetta scelta a runtime: la si avvia a script finito.
  if (!vm_.running() && pending_label_[0]) {
    run(pending_label_);
    pending_label_[0] = '\0';
  }
  if (!vm_.running() && !led_override_) set_led_color(0);
}

int StoryRoom::pick_from(LineDeck& deck, int count) {
  count = std::min(count, kMaxDeckLines);
  if (count == 0) return -1;
  int candidates[kMaxDeckLines];
  int n = 0;
  for (int pass = 0; pass < 2 && n == 0; ++pass) {
    // Finito il mazzo si ricomincia, ma mai con la stessa battuta appena detta.
    if (pass == 1) deck.used = 0;
    for (int i = 0; i < count; ++i) {
      if (!(deck.used & (1u << i)) && (i != deck.last || count == 1)) candidates[n++] = i;
    }
  }
  if (random_ == 0) random_ = platform::millis() | 1;
  const int pick = candidates[(engine::lcg_next(random_) >> 8) % static_cast<uint32_t>(n)];
  deck.used |= 1u << pick;
  deck.last = pick;
  return pick;
}

void StoryRoom::pick_cat_pet_line(bool with_purr) {
  const int pick = pick_from(cat_pets_, cat_pets_.count + (with_purr ? 1 : 0));
  if (pick < 0) return;
  if (pick == cat_pets_.count) {
    std::snprintf(pending_label_, sizeof(pending_label_), "cat_pet_purr");
  } else {
    std::snprintf(pending_label_, sizeof(pending_label_), "%s%d", kPetLinePrefix, pick + 1);
  }
}

void StoryRoom::play_voice() {
  const uint32_t cp = dialog().letter_this_tick();
  // Solo lettere e cifre "parlano": spazi e punteggiatura restano muti, come le pause.
  const bool sounding = (cp >= '0' && cp <= '9') || (cp >= 'A' && cp <= 'Z') || (cp >= 'a' && cp <= 'z') ||
                        (cp >= 0xC0 && cp <= 0x17F);
  if (!sounding || !voice_) return;
  if (letters_++ % (voice_->every ? voice_->every : 1) == 0) synth_.blip(*voice_);
}

void StoryRoom::play_menu_sounds() {
  const engine::ChoiceMenu& menu = choice_menu();
  if (menu.is_open() && menu.selected() != last_selected_) synth_.play(gen::audio::sfx_select);
  if (waiting_ == Waiting::Choice && !menu.is_open() && vm_.running()) {
    synth_.play(gen::audio::sfx_confirm);
    waiting_ = Waiting::Nothing;
  }
  last_selected_ = menu.selected();
}

bool StoryRoom::busy() const { return vm_.running() || RoomScene::busy(); }

bool StoryRoom::condition(const char* flag) const { return state_.flag_named(flag); }

void StoryRoom::draw_background(engine::Canvas& canvas) {
  if (visual_room_ == VisualRoom::Hub) {
    draw_hub_background(canvas, state_.flag(Flag::F_memory_1), state_.flag(Flag::F_memory_2),
                        state_.flag(Flag::F_memory_3), state_.flag(Flag::F_memory_aula),
                        state_.flag(Flag::F_seen_hub_apparition));
    if (mirror_halloween_) draw_mirror_halloween(canvas);
  }
  if (visual_room_ == VisualRoom::Library) {
    LibraryShelf shelf;
    const Counter books[] = {Counter::C_shelf_1, Counter::C_shelf_2, Counter::C_shelf_3, Counter::C_shelf_4,
                             Counter::C_shelf_5};
    for (int i = 0; i < 5; ++i) shelf.books[i] = state_.counter(books[i]);
    shelf.held = state_.counter(Counter::C_shelf_hand);
    draw_library_background(canvas, state_.flag(Flag::F_memory_1), shelf);
    library_magic_.draw_background(canvas);
  }
  if (visual_room_ == VisualRoom::Aula) draw_aula_background(canvas, aula_state());
  if (visual_room_ == VisualRoom::Station) {
    station_effects_.set_kuromi_waiting(state_.flag(Flag::F_seen_station_exit) &&
                                        !state_.flag(Flag::F_kuromi_kept));
    station_effects_.set_clocks(state_.counter(Counter::C_clock_left), state_.counter(Counter::C_clock_middle),
                                state_.counter(Counter::C_clock_right));
    station_effects_.draw_background(canvas);
  }
  if (visual_room_ == VisualRoom::Observer) observer_effects_.draw_background(canvas);
  // Nel buio il muso è lo sfondo e Bia gli passa davanti; nelle stanze vere compare sopra a tutto.
  if (face_in_background()) draw_cat_eyes(canvas);
  if (room()) draw_bia_things(canvas, room()->name, state_);
}

AulaState StoryRoom::aula_state() const {
  AulaState aula;
  constexpr Flag kPcFlags[] = {Flag::F_aula_pc_1L, Flag::F_aula_pc_1R, Flag::F_aula_pc_2L, Flag::F_aula_pc_2R,
                               Flag::F_aula_pc_3L, Flag::F_aula_pc_3R, Flag::F_aula_pc_4L, Flag::F_aula_pc_4R};
  static_assert(std::size(kPcFlags) == std::tuple_size_v<decltype(aula.pc_on)>);
  const bool completed = state_.flag(Flag::F_memory_aula);
  for (std::size_t i = 0; i < std::size(kPcFlags); ++i) aula.pc_on[i] = completed || state_.flag(kPcFlags[i]);
  aula.slide_glitched = state_.counter(Counter::C_aula_errors) >= 1;
  return aula;
}

void StoryRoom::draw_objects(engine::Canvas& canvas, int min_y, int max_y) {
  if (min_y >= max_y) return;
  if (visual_room_ == VisualRoom::Hub) draw_hub_objects(canvas, min_y, max_y, hub_ticks_);
  if (visual_room_ == VisualRoom::Library) {
    draw_library_objects(canvas, min_y, max_y, state_.flag(Flag::F_memory_1));
  }
  if (visual_room_ == VisualRoom::Aula) draw_aula_objects(canvas, min_y, max_y, aula_state());
  if (visual_room_ == VisualRoom::Station) station_effects_.draw_objects(canvas, min_y, max_y);
  if (visual_room_ == VisualRoom::Observer) observer_effects_.draw_objects(canvas, min_y, max_y);
}

void StoryRoom::draw_actor_overlay(engine::Canvas& canvas, const engine::Actor& actor) {
  if (&actor == find_actor("cat")) draw_cat_purr(canvas);
}

void StoryRoom::draw_overlay(engine::Canvas& canvas) {
  if (visual_room_ == VisualRoom::Station) station_effects_.draw_foreground(canvas);
  if (visual_room_ == VisualRoom::Library) library_magic_.draw_foreground(canvas);
  draw_heart(canvas);
  if (visual_room_ == VisualRoom::Hub && ring_level_ > 0) {
    engine::darken(canvas, 256 - ring_level_ * 5 / 8);
    draw_hub_ring(canvas, ring_level_, hub_ticks_);
  }
  if (image_) engine::draw_image(canvas, *image_, image_x_, image_y_);
  if (!face_in_background()) draw_cat_eyes(canvas);
  draw_led_indicator(canvas);
  engine::darken(canvas, fade_level_);
}

bool StoryRoom::face_in_background() const { return room() && std::strcmp(room()->name, "VOID") == 0; }

void StoryRoom::draw_cat_eyes(engine::Canvas& canvas) const {
  if (cat_eyes_ == CatEyes::None) return;
  cat_face::draw(canvas, cat_face::kAboveBottomBox,
                 cat_eyes_ == CatEyes::Half ? cat_face::half_closed() : cat_face::Look());
}

void StoryRoom::draw_cat_purr(engine::Canvas& canvas) {
  const engine::Actor* cat = find_actor("cat");
  if (cat_purr_ticks_ == 0 || !cat || !cat->visible || cat->facing() != engine::Facing::Down) return;
  // Coordinate degli occhi nel fotogramma frontale di cat.png, rispetto ai piedi.
  const int x = cat->x(), y = cat->y();
  constexpr uint16_t kFur = 0x0008, kLid = 0x52AB;
  canvas.fill_rect(x - 7, y - 23, 4, 2, kFur);
  canvas.fill_rect(x + 3, y - 23, 4, 2, kFur);
  canvas.fill_rect(x - 7, y - 22, 4, 1, kLid);
  canvas.fill_rect(x + 3, y - 22, 4, 1, kLid);
}

void StoryRoom::draw_heart(engine::Canvas& canvas) {
  if (heart_ticks_ == 0 || !heart_actor_) return;
  const engine::Actor* who = find_actor(heart_actor_);
  if (!who || !who->visible || !who->sheet()) return;
  constexpr uint16_t kHeart = 0xF2B4, kShine = 0xFE79;
  const int hx = who->x() - 3;
  const int hy = who->y() - who->sheet()->anchor_y - 6 - (kHeartTicks - heart_ticks_) / 6;
  canvas.fill_rect(hx, hy, 2, 1, kHeart);
  canvas.fill_rect(hx + 3, hy, 2, 1, kHeart);
  canvas.fill_rect(hx - 1, hy + 1, 7, 2, kHeart);
  canvas.fill_rect(hx, hy + 3, 5, 1, kHeart);
  canvas.fill_rect(hx + 1, hy + 4, 3, 1, kHeart);
  canvas.fill_rect(hx + 2, hy + 5, 1, 1, kHeart);
  canvas.fill_rect(hx, hy + 1, 1, 1, kShine);
}

void StoryRoom::draw_led_indicator(engine::Canvas& canvas) {
#ifndef ARDUINO
  if (led_rgb_) {
    const uint16_t color = ((led_rgb_ >> 8) & 0xF800) | ((led_rgb_ >> 5) & 0x07E0) | ((led_rgb_ >> 3) & 0x001F);
    canvas.fill_rect(462, 4, 10, 10, color);
  }
#endif
}

void StoryRoom::dialogue(const engine::ScriptSpeaker* speaker, const char* expression, const char* text) {
  if (!led_override_) set_led_color(speaker && speaker->led >= 0 ? static_cast<uint32_t>(speaker->led) : 0);
  engine::DialogBox::Line line;
  line.text = text ? text : "";
  line.cat_name = state_.cat_name;
  line.frame = dialogue_frame(speaker, line.text);
  if (!speaker && object_script_) line.style = object_frame(object_script_);
  voice_ = gen::audio::find_voice(speaker && speaker->voice ? speaker->voice : "narrator");
  if (!voice_) voice_ = &gen::audio::voice_narrator;
  letters_ = 0;
  if (speaker) {
    line.portrait = portrait(speaker->portrait, expression);
    line.asterisk = speaker->asterisk;
    line.speed = speaker->speed;
  }
  say(line);
  spoke_ = true;
  if (picture_shown() || (visual_room_ == VisualRoom::Hub && (ring_level_ > 0 || mirror_halloween_))) {
    dialog().set_on_top(false);
  }
  waiting_ = Waiting::Dialogue;
}

static_assert(engine::ScriptVM::kMaxChoices <= engine::ChoiceMenu::kMaxOptions, "ogni scelta dello script entra nel menu");

void StoryRoom::choice(const engine::ScriptChoice* options, uint16_t count) {
  const char* texts[engine::ChoiceMenu::kMaxOptions];
  const int n = count < engine::ChoiceMenu::kMaxOptions ? count : engine::ChoiceMenu::kMaxOptions;
  for (int i = 0; i < n; ++i) {
    texts[i] = options[i].text;
    choice_index_[i] = options[i].original_index;
  }
  if (talker_) {
    // Gli attori delle mappe si chiamano come le voci: il menu di un personaggio ha sempre la sua cornice.
    engine::ScriptSpeaker npc = {};
    npc.voice = talker_;
    ask(texts, n, picture_shown(), dialogue_frame(&npc, ""));
  } else if (spoke_) ask(texts, n, picture_shown(), dialog().frame(), dialog().style());
  else ask(texts, n, picture_shown(), engine::DialogBox::Frame::Narrator);
  last_selected_ = 0;
  waiting_ = Waiting::Choice;
}

void StoryRoom::cancel_choice() {
  if (waiting_ != Waiting::Choice) return;
  close_choice();
  dialog().close();
  vm_.stop();
  waiting_ = Waiting::Nothing;
  synth_.play(gen::audio::sfx_confirm);
}

uint16_t StoryRoom::choice_result() const { return choice_index_[choice_menu().selected()]; }

void StoryRoom::wait(uint16_t milliseconds) {
  timer_ticks_ = static_cast<int>((milliseconds + engine::kTickMs - 1) / engine::kTickMs);
  waiting_ = Waiting::Timer;
}

void StoryRoom::fade(bool fade_in) {
  fade_step_ = fade_in ? kFadeStep : -kFadeStep;
  waiting_ = Waiting::Fade;
}

void StoryRoom::room(const char* room_name, const char* spawn) {
  waiting_ = go_to(room_name, spawn) ? Waiting::Room : Waiting::Nothing;
}

void StoryRoom::move_to(const char* actor, const char* spawn) {
  waiting_ = Waiting::Nothing;
  engine::Actor* a = find_actor(actor);
  if (!a) return;
  if (const gen::map::Object* target = find_spawn(spawn)) {
    a->place(target->x, target->y);
    return;
  }
  char message[64];
  std::snprintf(message, sizeof(message), "spawn inesistente per move: %s", spawn);
  platform::log(message);
}

void StoryRoom::walk_to(const char* actor, const char* spawn) {
  if (const gen::map::Object* target = find_spawn(spawn)) {
    waiting_ = walk(actor, target->x, target->y) ? Waiting::Walk : Waiting::Nothing;
    return;
  }
  // "walk bia to tommi": gli si mette accanto, dal lato da cui arriva.
  engine::Actor* walker = find_actor(actor);
  engine::Actor* other = find_actor(spawn);
  if (walker && other && walker != other) {
    const int x = other->x() + (walker->x() < other->x() ? -kBeside : kBeside);
    waiting_ = walk(actor, x, other->y()) ? Waiting::Walk : Waiting::Nothing;
    if (waiting_ == Waiting::Walk) {
      approach_walker_ = actor;
      approach_target_ = spawn;
    }
    return;
  }
  char message[64];
  std::snprintf(message, sizeof(message), "spawn inesistente per walk: %s", spawn);
  platform::log(message);
  waiting_ = Waiting::Nothing;
}

// Arrivata di fianco, l'ultimo passo è in verticale: si girano uno verso l'altra.
void StoryRoom::face_after_approach() {
  if (!approach_walker_ || walking()) return;
  engine::Actor* walker = find_actor(approach_walker_);
  engine::Actor* other = find_actor(approach_target_);
  if (walker && other) {
    const bool left_of = walker->x() < other->x();
    walker->face(left_of ? engine::Facing::Right : engine::Facing::Left);
    other->face(left_of ? engine::Facing::Left : engine::Facing::Right);
  }
  approach_walker_ = nullptr;
  approach_target_ = nullptr;
}

void StoryRoom::move_by(const char* actor, int16_t dx, int16_t dy) {
  waiting_ = Waiting::Nothing;
  if (engine::Actor* a = find_actor(actor)) a->place(a->x() + dx, a->y() + dy);
}

void StoryRoom::face(const char* actor, uint16_t direction) {
  // storyc numera up, down, left, right; Facing segue le righe dei fogli di sprite.
  static constexpr engine::Facing kFacing[] = {engine::Facing::Up, engine::Facing::Down, engine::Facing::Left,
                                               engine::Facing::Right};
  engine::Actor* a = find_actor(actor);
  if (a && direction < 4) a->face(kFacing[direction]);
}

void StoryRoom::show_actor(const char* actor) {
  if (engine::Actor* a = find_actor(actor)) a->visible = true;
}

void StoryRoom::hide_actor(const char* actor) {
  if (engine::Actor* a = find_actor(actor)) a->visible = false;
}

void StoryRoom::show_image(const char* image, int16_t x, int16_t y) {
  char path[48];
  std::snprintf(path, sizeof(path), "images/%s", image);
  image_ = gen::img::find(path);
  cat_eyes_ = CatEyes::None;  // come un'immagine: quella nuova prende il posto del muso
  image_x_ = x;
  image_y_ = y;
}

void StoryRoom::hide_image() {
  image_ = nullptr;
  cat_eyes_ = CatEyes::None;
}

void StoryRoom::sfx(const char* sound) {
  if (const engine::Sfx* s = gen::audio::find_sfx(sound)) synth_.play(*s);
}

void StoryRoom::music(const char* name) {
  desired_music_ = gen::audio::find_music(name);
  music_pending_ = true;
  apply_music();
}

void StoryRoom::apply_music() {
  if (music_pending_ && synth_.play_music(desired_music_)) music_pending_ = false;
}

void StoryRoom::set_led_color(uint32_t rgb) {
  led_rgb_ = rgb;
  platform::set_led(static_cast<uint8_t>(rgb >> 16), static_cast<uint8_t>(rgb >> 8), static_cast<uint8_t>(rgb));
}

void StoryRoom::led(uint8_t red, uint8_t green, uint8_t blue) {
  const uint32_t rgb = (static_cast<uint32_t>(red) << 16) | (static_cast<uint32_t>(green) << 8) | blue;
  led_override_ = rgb != 0;
  set_led_color(rgb);
}

void StoryRoom::checkpoint() { save(); }

void StoryRoom::on_room_entered(const char* room, const char* spawn) {
  visual_room_ = VisualRoom::None;
  heart_ticks_ = 0;
  cat_purr_ticks_ = 0;
  library_magic_.reset();
  ring_level_ = 0;
  ring_step_ = 0;
  mirror_halloween_ = false;
  if (std::strcmp(room, "HUB") == 0) {
    visual_room_ = VisualRoom::Hub;
  } else if (std::strcmp(room, "LIBRARY") == 0) {
    visual_room_ = VisualRoom::Library;
  } else if (std::strcmp(room, "AULA") == 0) {
    visual_room_ = VisualRoom::Aula;
  } else if (std::strcmp(room, "STATION") == 0) {
    visual_room_ = VisualRoom::Station;
    station_effects_.reset(state_.flag(Flag::F_memory_2));
  } else if (std::strcmp(room, "OBSERVER") == 0) {
    visual_room_ = VisualRoom::Observer;
    observer_effects_.reset(state_.flag(Flag::F_memory_3));
    observer_effects_.set_pipes(state_);
  }
  led(0, 0, 0);
  approach_walker_ = nullptr;
  if (stay_room_ && std::strcmp(room, stay_room_) != 0) stay_room_ = nullptr;
  // Il flag si consuma qui, prima del salvataggio: ricaricando nell'HUB lo sta già seguendo.
  if (visual_room_ == VisualRoom::Hub && state_.flag(Flag::F_bia_catching_up)) {
    state_.flag(Flag::F_bia_catching_up) = false;
    refresh_follower();
    follower_arrives_later(kBiaLateTicks);
  }
  // Se Bia è entrata con lui, la stanza può mandarla a fare le sue cose (bia_enter_<stanza>).
  if (follower(room)) {
    char label[sizeof(pending_label_)];
    int n = std::snprintf(label, sizeof(label), "bia_enter_");
    for (const char* c = room; *c && n + 1 < static_cast<int>(sizeof(label)); ++c) {
      label[n++] = static_cast<char>(*c >= 'A' && *c <= 'Z' ? *c - 'A' + 'a' : *c);
    }
    label[n] = '\0';
    if (has_label(label)) std::snprintf(pending_label_, sizeof(pending_label_), "%s", label);
  }
  switch (visual_room_) {
    case VisualRoom::Hub: music("calm"); break;
    case VisualRoom::Library: music("library"); break;
    case VisualRoom::Station: music("station"); break;
    case VisualRoom::Aula: music("aula"); break;
    case VisualRoom::Observer: music("observer"); break;
    case VisualRoom::None: music(nullptr); break;
  }
  // Il buio (prologo, finale) non è un posto da cui ripartire: si tiene l'ultima stanza vera.
  if (std::strcmp(room, "VOID") == 0) return;
  std::snprintf(where_.room, sizeof(where_.room), "%s", room);
  std::snprintf(where_.spawn, sizeof(where_.spawn), "%s", spawn ? spawn : "");
  save();
}

void StoryRoom::save() {
  // Prima di essere mai entrati in una stanza vera (prologo) non c'è niente da salvare.
  if (where_.room[0] == '\0') return;
  if (!engine::save_game(state_, where_)) platform::log("salvataggio non riuscito");
}

const char* StoryRoom::follower(const char* room) const {
  // Nel buio prologo e finale mettono in scena Bia da soli.
  if (!state_.flag(Flag::F_bia_following) || std::strcmp(room, "VOID") == 0) return nullptr;
  if (stay_room_ && std::strcmp(room, stay_room_) == 0) return nullptr;
  // Rimasta a finire le sue cose in un ricordo: fuori dall'HUB non c'è ancora.
  if (state_.flag(Flag::F_bia_catching_up)) return nullptr;
  return "bia";
}

const char* StoryRoom::follower_script() const {
  // Senza l'etichetta, nelle stanze dove la mappa non le dà uno script semplicemente non parla.
  return has_label("bia_follow_talk") ? "bia_follow_talk" : nullptr;
}

const gen::map::Object* StoryRoom::bia_spot() const {
  const gen::map::Room* current = room();
  for (int i = 0; current && i < current->object_count; ++i) {
    const auto& o = current->objects[i];
    if (o.kind == gen::map::Kind::Npc && std::strcmp(o.actor, "bia") == 0) return &o;
  }
  return nullptr;
}

void StoryRoom::special(const char* scene) {
  // Solo le scene che aspettano lo reimpostano: un'attesa vecchia bloccherebbe lo script.
  waiting_ = Waiting::Nothing;
  if (visual_room_ == VisualRoom::Library && std::strcmp(scene, "library_spell") == 0) {
    library_magic_.start();
    return;
  }
  side_ = nullptr;
  if (std::strcmp(scene, "check_postit") == 0) {
    Postit note;
    const int slot = state_.counter(gen::story::Counter::C_postit_slot) - 1;
    state_.flag(Flag::F_postit_drawn) = PostitAlbum().read(slot, note) == PostitAlbum::Status::Saved;
    return;
  }
  if (drawing_ && (std::strcmp(scene, "draw_postit") == 0 || std::strcmp(scene, "postit_album") == 0 ||
                   std::strcmp(scene, "show_postit") == 0)) {
    side_ = drawing_;
    if (std::strcmp(scene, "draw_postit") == 0) drawing_->open_new(this);
    else if (std::strcmp(scene, "show_postit") == 0)
      drawing_->open_present(this, state_.counter(gen::story::Counter::C_postit_slot) - 1);
    else drawing_->open(this);
    waiting_ = Waiting::Side;
    return;
  }
  if (handle_special(scene)) return;
  if (visual_room_ == VisualRoom::Station && std::strcmp(scene, "station_calm") == 0) {
    station_effects_.solve();
    return;
  }
  if (visual_room_ == VisualRoom::Station && std::strcmp(scene, "station_train") == 0) {
    station_effects_.start_train();
    waiting_ = Waiting::StationTrain;
    return;
  }
  if (visual_room_ == VisualRoom::Observer && std::strcmp(scene, "observer_reveal") == 0) {
    observer_effects_.reveal();
    return;
  }
  if (visual_room_ == VisualRoom::Hub && std::strcmp(scene, "hub_ring") == 0) {
    ring_step_ = 8;
    return;
  }
  if (visual_room_ == VisualRoom::Hub && std::strcmp(scene, "hub_ring_end") == 0) {
    ring_step_ = -6;
    return;
  }
  if (visual_room_ == VisualRoom::Hub && std::strcmp(scene, "mirror_halloween") == 0) {
    mirror_halloween_ = true;
    return;
  }
  if (visual_room_ == VisualRoom::Hub && std::strcmp(scene, "mirror_clear") == 0) {
    mirror_halloween_ = false;
    return;
  }
  if (std::strcmp(scene, "cat_heart") == 0 || std::strcmp(scene, "bia_heart") == 0) {
    heart_actor_ = std::strcmp(scene, "cat_heart") == 0 ? "cat" : "bia";
    heart_ticks_ = kHeartTicks;
    return;
  }
  if (std::strcmp(scene, "cat_pet_line") == 0 || std::strcmp(scene, "cat_pet_line_purr") == 0) {
    pick_cat_pet_line(std::strcmp(scene, "cat_pet_line_purr") == 0);
    return;
  }
  if (std::strcmp(scene, "cat_eyes") == 0 || std::strcmp(scene, "cat_eyes_half") == 0) {
    cat_eyes_ = std::strcmp(scene, "cat_eyes") == 0 ? CatEyes::Open : CatEyes::Half;
    image_ = nullptr;
    return;
  }
  if (std::strcmp(scene, "cat_talk_line") == 0) {
    const int pick = pick_from(cat_talks_, cat_talks_.count);
    if (pick >= 0) std::snprintf(pending_label_, sizeof(pending_label_), "%s%d", kTalkLinePrefix, pick + 1);
    return;
  }
  if (std::strcmp(scene, "cat_purr") == 0) {
    if (engine::Actor* cat = find_actor("cat")) cat->face(engine::Facing::Down);
    cat_purr_ticks_ = kCatPurrTicks;
    return;
  }
  if (std::strcmp(scene, "bia_follow") == 0) {
    // Il flag è salvato: così Bia continua a seguirlo anche dopo aver ricaricato la partita.
    state_.flag(Flag::F_bia_following) = true;
    stay_room_ = nullptr;
    refresh_follower();
    return;
  }
  if (std::strcmp(scene, "bia_follow_later") == 0) {
    // Resta qui finché Tommi non esce; salvato, così anche ricaricando lo raggiunge nell'HUB.
    const gen::map::Room* current = room();
    state_.flag(Flag::F_bia_following) = true;
    state_.flag(Flag::F_bia_catching_up) = true;
    stay_room_ = current ? current->name : nullptr;
    refresh_follower();
    save();
    return;
  }
  if (std::strcmp(scene, "bia_stay") == 0 || std::strcmp(scene, "bia_to_spot") == 0) {
    // Resta solo in questa stanza: uscendo torna a seguirlo, e non serve salvarlo
    // perché rientrando (o ricaricando) è bia_enter_<stanza> a rimandarla al suo posto.
    const gen::map::Room* current = room();
    if (!current || !follower(current->name)) return;
    stay_room_ = current->name;
    refresh_follower();
    // Senza aspettare: le scene d'arrivo vanno avanti mentre lei raggiunge il suo posto.
    const gen::map::Object* spot = bia_spot();
    if (std::strcmp(scene, "bia_to_spot") == 0 && spot) walk("bia", spot->x, spot->y);
    return;
  }
  if (std::strcmp(scene, "companion") == 0 && companion_) {
    // Il companion ha il suo muso; tornando qui a camminare non deve restare quello del finale.
    hide_image();
    switch_scene(companion_);
    return;
  }
  if (std::strcmp(scene, "name_entry") == 0) side_ = name_entry_;
  if (std::strcmp(scene, "birthday") == 0) side_ = birthday_;
  if (side_) {
    side_->open(this);
    waiting_ = Waiting::Side;
    return;
  }
  char message[64];
  std::snprintf(message, sizeof(message), "scena speciale non ancora fatta: %s", scene);
  platform::log(message);
}

bool StoryRoom::action_done() const {
  switch (waiting_) {
    case Waiting::Dialogue: return !dialog().is_open();
    case Waiting::Choice: return !choice_menu().is_open();
    case Waiting::StationTrain: return station_effects_.train_ready();
    case Waiting::Timer: return timer_ticks_ == 0;
    case Waiting::Fade: return fade_step_ == 0;
    case Waiting::Room: return !changing_room();
    case Waiting::Side: return side_ && side_->finished() && !changing_room();
    case Waiting::Walk: return !walking();
    case Waiting::Nothing: return true;
  }
  return true;
}

void StoryRoom::error(const char* message, uint16_t offset) {
  char text[96];
  std::snprintf(text, sizeof(text), "errore nello script a %u: %s", offset, message);
  platform::log(text);
}

}  // namespace game
