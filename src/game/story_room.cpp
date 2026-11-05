#include "story_room.h"
#include "music_tracks.h"

#include <cstdio>
#include <cstring>

#include "../engine/game_loop.h"
#include "../engine/image.h"
#include "../generated/audio.h"

namespace game {

namespace {

constexpr int kFadeStep = 32;  // 8 tick, come le dissolvenze tra scene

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
      vm_(engine::ScriptProgram::generated(), state, *this) {}

bool StoryRoom::run(const char* label) {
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
  const bool muted = condition("audio_muted");
  if ((!sound_initialized_ || muted != applied_muted_) && synth_.set_muted(muted)) {
    applied_muted_ = muted;
    sound_initialized_ = true;
  }
}

void StoryRoom::toggle_sound() {
  const auto id = static_cast<std::size_t>(gen::story::Flag::F_audio_muted);
  state_.flags[id] = !state_.flags[id];
  apply_sound_setting();
  // Cambiare audio conserva l'ultimo checkpoint, anche a metà dialogo o nel companion.
  engine::GameState saved;
  engine::SavePoint point;
  if (!engine::load_game(saved, point)) {
    platform::log("preferenza audio non salvata: checkpoint non disponibile");
    return;
  }
  saved.flags[id] = state_.flags[id];
  if (!engine::save_game(saved, point)) platform::log("salvataggio audio non riuscito");
}

void StoryRoom::update(const engine::Input& input) {
  apply_sound_setting();
  apply_music();
  if (paused()) {
    if (pause_.update(input, state_) == PauseMenu::Action::ToggleSound) {
      toggle_sound();
      pause_.open(state_);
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
  if (visual_room_ == VisualRoom::Observer) observer_effects_.update();
  RoomScene::update(input);
  play_voice();
  play_menu_sounds();
  if (timer_ticks_ > 0) --timer_ticks_;
  if (fade_step_ != 0) {
    fade_level_ += fade_step_;
    if (fade_level_ <= 0 || fade_level_ >= 256) {
      fade_level_ = fade_level_ <= 0 ? 0 : 256;
      fade_step_ = 0;
    }
  }
  vm_.tick();
  if (!vm_.running() && !led_override_) set_led_color(0);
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

bool StoryRoom::condition(const char* flag) const {
  for (std::size_t i = 0; i < gen::story::kFlagCount; ++i) {
    if (std::strcmp(gen::story::kFlagNames[i].name, flag) == 0) return state_.flags[gen::story::kFlagNames[i].id];
  }
  return false;
}

void StoryRoom::draw_background(engine::Canvas& canvas) {
  if (visual_room_ == VisualRoom::Station) station_effects_.draw_background(canvas);
  if (visual_room_ == VisualRoom::Observer) observer_effects_.draw_background(canvas);
}

void StoryRoom::draw_overlay(engine::Canvas& canvas) {
  if (visual_room_ == VisualRoom::Station) station_effects_.draw_foreground(canvas);
  if (image_) engine::draw_image(canvas, *image_, image_x_, image_y_);
  draw_led_indicator(canvas);
  engine::darken(canvas, fade_level_);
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
  voice_ = gen::audio::find_voice(speaker && speaker->voice ? speaker->voice : "narrator");
  if (!voice_) voice_ = &gen::audio::voice_narrator;
  letters_ = 0;
  if (speaker) {
    line.portrait = portrait(speaker->portrait, expression);
    line.asterisk = speaker->asterisk;
    line.speed = speaker->speed;
  }
  say(line);
  if (image_) dialog().set_on_top(false);
  waiting_ = Waiting::Dialogue;
}

void StoryRoom::choice(const engine::ScriptChoice* options, uint16_t count) {
  const char* texts[engine::ChoiceMenu::kMaxOptions];
  const int n = count < engine::ChoiceMenu::kMaxOptions ? count : engine::ChoiceMenu::kMaxOptions;
  for (int i = 0; i < n; ++i) {
    texts[i] = options[i].text;
    choice_index_[i] = options[i].original_index;
  }
  ask(texts, n, image_ != nullptr);
  last_selected_ = 0;
  waiting_ = Waiting::Choice;
}

uint16_t StoryRoom::choice_result() const { return choice_index_[choice_menu().selected()]; }

void StoryRoom::wait(uint16_t milliseconds) {
  timer_ticks_ = (milliseconds + engine::GameLoop::kTickMs - 1) / engine::GameLoop::kTickMs;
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
  engine::Actor* a = find_actor(actor);
  const gen::map::Room* current = room();
  if (!a || !current) return;
  for (int i = 0; i < current->object_count; ++i) {
    const auto& o = current->objects[i];
    if (o.kind == gen::map::Kind::Spawn && std::strcmp(o.name, spawn) == 0) a->place(o.x, o.y);
  }
}

void StoryRoom::move_by(const char* actor, int16_t dx, int16_t dy) {
  if (engine::Actor* a = find_actor(actor)) a->place(a->x() + dx, a->y() + dy);
}

void StoryRoom::face(const char* actor, uint16_t direction) {
  if (engine::Actor* a = find_actor(actor)) a->face(static_cast<engine::Facing>(direction));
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
  image_x_ = x;
  image_y_ = y;
}

void StoryRoom::hide_image() { image_ = nullptr; }

void StoryRoom::sfx(const char* sound) {
  if (const engine::Sfx* s = gen::audio::find_sfx(sound)) synth_.play(*s);
}

void StoryRoom::music(const char* name) {
  desired_music_ = name ? find_music(name) : nullptr;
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
void StoryRoom::give(const char*, const char*, const char*) {}

void StoryRoom::checkpoint() { save(); }

void StoryRoom::on_room_entered(const char* room, const char* spawn) {
  visual_room_ = VisualRoom::None;
  if (std::strcmp(room, "STATION") == 0) {
    visual_room_ = VisualRoom::Station;
    station_effects_.reset(condition("memory_2"));
  } else if (std::strcmp(room, "OBSERVER") == 0) {
    visual_room_ = VisualRoom::Observer;
    observer_effects_.reset(condition("memory_3"), condition("seen_observer_exit"));
  }
  led(0, 0, 0);
  if (std::strcmp(room, "HUB") == 0) music("calm");
  else if (std::strcmp(room, "LIBRARY") == 0 || std::strcmp(room, "STATION") == 0) music("memory");
  else if (std::strcmp(room, "OBSERVER") == 0) music("observer");
  else music(nullptr);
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

void StoryRoom::special(const char* scene) {
  side_ = nullptr;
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
  if (visual_room_ == VisualRoom::Observer && std::strcmp(scene, "observer_close") == 0) {
    observer_effects_.close_eye();
    waiting_ = Waiting::ObserverEye;
    return;
  }
  if (std::strcmp(scene, "companion") == 0 && companion_) {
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
    case Waiting::ObserverEye: return observer_effects_.eye_closed();
    case Waiting::Timer: return timer_ticks_ == 0;
    case Waiting::Fade: return fade_step_ == 0;
    case Waiting::Room: return !changing_room();
    case Waiting::Side: return side_ && side_->finished() && !changing_room();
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
