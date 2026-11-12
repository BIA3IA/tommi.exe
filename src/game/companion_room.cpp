#include "companion_room.h"

#include <cstdio>
#include <cstring>

#include "../engine/font.h"
#include "../engine/random.h"
#include "../engine/save.h"

namespace game {

namespace {

using engine::Canvas;
using gen::story::Flag;

constexpr int kCell = 6;  // gli occhi sono pixel art: celle da 6 px
constexpr int kEyeW = 18;
constexpr int kEyeH = 12;
constexpr int kEyeGap = 160;
constexpr int kEyeY = 110;
constexpr int kHappyTicks = 40;
// Col pennino si sbaglia di qualche pixel: vale anche un tocco appena fuori o tra i due occhi.
constexpr int kPetMargin = 16;

bool on_eyes(int x, int y) {
  const int half_w = (kEyeGap + kEyeW * kCell) / 2 + kPetMargin;
  const int half_h = kEyeH * kCell / 2 + kPetMargin;
  return x >= Canvas::kWidth / 2 - half_w && x < Canvas::kWidth / 2 + half_w && y >= kEyeY - half_h &&
         y < kEyeY + half_h;
}

constexpr uint32_t kSleepyAfter = 30 * 60;   // un minuto senza tasti
constexpr uint32_t kAsleepAfter = 30 * 120;  // due minuti
constexpr uint32_t kUnattended = 30 * 20;
constexpr uint8_t kAwakeLight = 255;
constexpr uint8_t kAsleepLight = 40;

constexpr uint16_t kIris = 0xC6E8;
constexpr uint16_t kRim = 0x73E3;
constexpr uint16_t kShine = 0xFFFC;
constexpr uint16_t kHeart = 0xF94A;
constexpr uint16_t kRain = 0x5D9F;
constexpr uint16_t kPupil = 0x0841;

constexpr char kLinePrefix[] = "companion_line_";

bool any_button(const engine::Input& input) {
  return input.pressed(platform::BTN_A) || input.pressed(platform::BTN_B) ||
         input.pressed(platform::BTN_MENU) || input.pressed(platform::BTN_UP) ||
         input.pressed(platform::BTN_DOWN) || input.pressed(platform::BTN_LEFT) ||
         input.pressed(platform::BTN_RIGHT);
}

}  // namespace

CompanionRoom::CompanionRoom(engine::SceneManager& scenes, engine::GameState& state, engine::Synth& synth,
                             StoryRoom& story)
    : StoryRoom(scenes, state, synth), story_(story) {
  for (std::size_t i = 0; i < gen::story::kLabelCount; ++i) {
    if (std::strncmp(gen::story::kLabels[i].name, kLinePrefix, sizeof(kLinePrefix) - 1) == 0) ++line_count_;
  }
}

void CompanionRoom::enter() {
  StoryRoom::enter();
  start_in("VOID", "center");
  if (engine::Actor* tommi = find_actor("tommi")) tommi->visible = false;
  if (engine::Actor* bia = find_actor("bia")) bia->visible = false;
  idle_ticks_ = kUnattended;  // appena acceso non ha ancora visto nessuno
  chatter_in_ = 30 * 20;
  set_mood(Mood::Happy, 45);
  platform::set_backlight(kAwakeLight);
}

void CompanionRoom::set_mood(Mood mood, int ticks) {
  mood_ = mood;
  mood_ticks_ = ticks;
}

bool CompanionRoom::handle_special(const char* name) {
  if (std::strcmp(name, "rain") == 0) {
    set_mood(Mood::Rain, 120);
  } else if (std::strcmp(name, "kiss") == 0) {
    set_mood(Mood::Kiss, 75);
  } else if (std::strcmp(name, "happy") == 0) {
    set_mood(Mood::Happy, 60);
  } else if (std::strcmp(name, "chatter") == 0) {
    chatter_pending_ = true;
  } else if (std::strcmp(name, "toggle_sound") == 0) {
    toggle_sound();
  } else if (std::strcmp(name, "replay") == 0) {
    replay();
  } else {
    return false;
  }
  return true;
}

void CompanionRoom::replay() {
  // Si ricomincia la storia conservando nome, sblocco e preferenza audio.
  engine::GameState& s = state();
  char name[sizeof(s.cat_name)];
  std::memcpy(name, s.cat_name, sizeof(name));
  const bool muted = s.flag(Flag::F_audio_muted);
  s = engine::GameState();
  s.flag(Flag::F_audio_muted) = muted;
  std::memcpy(s.cat_name, name, sizeof(name));
  s.flag(Flag::F_companion_unlocked) = true;
  s.flag(Flag::F_replay_active) = true;
  engine::SavePoint start;
  std::snprintf(start.room, sizeof(start.room), "HUB");
  std::snprintf(start.spawn, sizeof(start.spawn), "start");
  engine::save_game(s, start);
  story_.start_in("VOID", "center");
  story_.run("boot");
  switch_scene(&story_);
}

void CompanionRoom::start_chatter() {
  if (line_count_ == 0) return;
  char label[32];
  const uint32_t line = (engine::lcg_next(random_) >> 8) % static_cast<uint32_t>(line_count_);
  std::snprintf(label, sizeof(label), "%s%d", kLinePrefix, static_cast<int>(line) + 1);
  run(label);
}

void CompanionRoom::react(const engine::Input& input) {
  int tx = 0, ty = 0;
  if (input.tapped(tx, ty) && on_eyes(tx, ty)) {
    // Una carezza sveglia piano: niente spavento come con i tasti.
    platform::set_backlight(kAwakeLight);
    idle_ticks_ = 0;
    set_mood(Mood::Happy, kHappyTicks);
    return;
  }

  if (!any_button(input)) return;

  if (mood_ == Mood::Asleep || mood_ == Mood::Sleepy) {
    platform::set_backlight(kAwakeLight);
    set_mood(Mood::Startled, 20);
    idle_ticks_ = 0;
    return;
  }
  idle_ticks_ = 0;
  if (input.pressed(platform::BTN_MENU)) {
    run("companion_menu");
  } else if (input.pressed(platform::BTN_A)) {
    // Prima guarda il tasto, poi è contento.
    set_mood(Mood::Curious, 18);
  } else if (input.pressed(platform::BTN_B)) {
    set_mood(Mood::Content, 30);
  } else if (input.pressed(platform::BTN_LEFT)) {
    look_ = -3;
    look_in_ = 60;
  } else if (input.pressed(platform::BTN_RIGHT)) {
    look_ = 3;
    look_in_ = 60;
  }
}

void CompanionRoom::update(const engine::Input& input) {
  apply_sound_setting();
  ++ticks_;
  if (script_running() || dialog().is_open() || choice_menu().is_open() || changing_room()) {
    int tx = 0, ty = 0;
    const bool active = any_button(input) || (input.tapped(tx, ty) && on_eyes(tx, ty));
    if (active && (mood_ == Mood::Asleep || mood_ == Mood::Sleepy)) {
      react(input);
      return;  // Il tasto che sveglia non risponde alla domanda rimasta aperta.
    }
    idle_ticks_ = active ? 0 : idle_ticks_ + 1;
    update_sleep();
    if (mood_ == Mood::Asleep) return;
    // Una battuta a cui nessuno risponde si chiude da sola, poi il gatto può dormire.
    if (idle_ticks_ > kUnattended && dialog().is_open() && dialog().page_complete()) dialog().close();
    StoryRoom::update(input);
    return;
  }
  if (chatter_pending_) {
    chatter_pending_ = false;
    start_chatter();
    return;
  }

  react(input);
  ++idle_ticks_;

  if (mood_ticks_ > 0 && --mood_ticks_ == 0) {
    if (mood_ == Mood::Curious) {
      set_mood(Mood::Happy, kHappyTicks);
    } else {
      set_mood(Mood::Idle, 0);
    }
  }
  if (mood_ == Mood::Idle || mood_ == Mood::Sleepy) {
    update_sleep();
  }

  if (--blink_in_ <= 0) {
    blink_ticks_ = 5;
    blink_in_ = 75 + static_cast<int>((engine::lcg_next(random_) >> 10) % 120);
  }
  if (blink_ticks_ > 0) --blink_ticks_;
  if (--look_in_ <= 0) {
    const uint32_t r = engine::lcg_next(random_);
    look_ = static_cast<int>((r >> 12) % 5) - 2;
    look_in_ = 60 + static_cast<int>((r >> 4) % 120);
  }

  // Parla solo se c'è qualcuno (un tasto negli ultimi 20 secondi); altrimenti la battuta
  // aspetta che torni.
  if (mood_ == Mood::Idle && chatter_in_ > 0) --chatter_in_;
  if (mood_ == Mood::Idle && chatter_in_ == 0 && idle_ticks_ < kUnattended) {
    chatter_in_ = 30 * (180 + (engine::lcg_next(random_) >> 16) % 180);  // tra tre e sei minuti
    start_chatter();
  }
}

void CompanionRoom::update_sleep() {
  if (idle_ticks_ > kAsleepAfter) {
    set_mood(Mood::Asleep, 0);
    platform::set_backlight(kAsleepLight);
  } else if (idle_ticks_ > kSleepyAfter) {
    set_mood(Mood::Sleepy, 0);
  }
}

void CompanionRoom::draw_eye(Canvas& c, int cx, int cy, bool left) const {
  const int x0 = cx - kEyeW * kCell / 2;
  const int y0 = cy - kEyeH * kCell / 2;
  if (!c.touches(y0, kEyeH * kCell)) return;

  const bool happy = mood_ == Mood::Happy || mood_ == Mood::Kiss;
  const bool closed = mood_ == Mood::Content || mood_ == Mood::Asleep || blink_ticks_ > 0;
  // open: quanta parte dell'occhio non è coperta dalla palpebra (1 tutto aperto).
  float open = mood_ == Mood::Sleepy ? 0.45f : 1.0f;
  int pupil = 1;
  if (mood_ == Mood::Curious) pupil = 3;
  if (mood_ == Mood::Startled) pupil = 4;
  int look = mood_ == Mood::Rain ? 0 : look_;
  if (mood_ == Mood::Curious) look = left ? 2 : -2;

  for (int j = 0; j < kEyeH; ++j) {
    if (!c.touches(y0 + j * kCell, kCell)) continue;
    for (int i = 0; i < kEyeW; ++i) {
      const float nx = (i + 0.5f - kEyeW / 2.0f) / (kEyeW / 2.0f);
      const float ny = (j + 0.5f - kEyeH / 2.0f) / (kEyeH / 2.0f);
      uint16_t color = 0;
      if (happy) {
        // Occhi a "^": un arco sottile.
        const float arc = -0.35f + 0.9f * nx * nx;
        if (nx * nx < 0.8f && ny > arc - 0.25f && ny < arc + 0.15f) color = kIris;
      } else if (closed) {
        if (nx * nx < 0.85f && ny > -0.05f && ny < 0.2f) color = kRim;
      } else {
        const float r = nx * nx + ny * ny;
        if (r <= 1.0f && ny >= 1.0f - 2.0f * open) {
          color = r > 0.72f ? kRim : kIris;
          const int px = i - kEyeW / 2 - look;
          if (px >= -pupil && px < pupil && ny > -0.85f && ny < 0.85f) color = kPupil;
          if (i == kEyeW / 2 + 3 + look && j == 3 && open > 0.9f) color = kShine;
        }
      }
      if (color) c.fill_rect(x0 + i * kCell, y0 + j * kCell, kCell, kCell, color);
    }
  }
}

void CompanionRoom::draw_overlay(Canvas& c) {
  draw_eye(c, Canvas::kWidth / 2 - kEyeGap / 2, kEyeY, true);
  draw_eye(c, Canvas::kWidth / 2 + kEyeGap / 2, kEyeY, false);

  if (mood_ == Mood::Kiss) {
    engine::Font::draw_glyph(c, Canvas::kWidth / 2 - 12, 30 + (ticks_ / 6) % 4, 0x2661, kHeart, 4);
  }
  if (mood_ == Mood::Asleep) {
    const int t = static_cast<int>(ticks_ % 90);
    engine::Font::draw_text(c, 330 + t / 6, 70 - t / 3, "z", 0x8410, 2);
    engine::Font::draw_text(c, 350 + t / 9, 50 - t / 4, "z", 0x8410, 3);
  }
  if (mood_ == Mood::Rain) {
    for (int k = 0; k < 24; ++k) {
      const int x = (k * 53 + 17) % Canvas::kWidth;
      const int y = static_cast<int>((static_cast<uint32_t>(k) * 37 + ticks_ * 9) % Canvas::kHeight);
      c.fill_rect(x, y, 2, 10, kRain);
    }
  }
  StoryRoom::draw_overlay(c);
}

}  // namespace game
