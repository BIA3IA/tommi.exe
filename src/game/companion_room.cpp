#include "companion_room.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iterator>

#include "../engine/color.h"
#include "../engine/font.h"
#include "../engine/random.h"
#include "../engine/save.h"
#include "../generated/audio.h"

namespace game {

namespace {

using engine::Canvas;
using gen::story::Counter;
using gen::story::Flag;

constexpr int kCell = 7;  // gli occhi sono pixel art: celle da 7 px
constexpr int kEyeW = 16;
constexpr int kEyeH = 14;
constexpr int kEyeGap = 170;
constexpr int kEyeY = 140;
constexpr int kNoseY = kEyeY + 42;  // sopra il riquadro dei dialoghi, che parte a y 208
constexpr int kHappyTicks = 40;
// Col dito si sbaglia di parecchi pixel: vale anche un tocco fuori dagli occhi o tra i due.
constexpr int kPetMargin = 32;
constexpr int kRubForPet = 140;  // pixel di strofinata per una carezza

bool on_eyes(int x, int y) {
  const int half_w = (kEyeGap + kEyeW * kCell) / 2 + kPetMargin;
  const int half_h = kEyeH * kCell / 2 + kPetMargin;
  return x >= Canvas::kWidth / 2 - half_w && x < Canvas::kWidth / 2 + half_w && y >= kEyeY - half_h &&
         y < kEyeY + half_h;
}

constexpr uint32_t kUnattended = 30 * 20;
constexpr uint8_t kAwakeLight = 255;
constexpr uint8_t kAsleepLight = 40;

constexpr uint16_t kIris = 0xFC00;
constexpr uint16_t kRim = 0xC920;
constexpr uint16_t kEggIris = 0x9A5F;  // il viola di Bia
constexpr uint16_t kEggRim = 0x5810;
constexpr uint16_t kNose = 0xFB56;
constexpr uint16_t kMouth = 0xD3D2;
constexpr uint16_t kNoseLight = 0xFDBA;
constexpr uint16_t kShine = 0xFFFC;
constexpr uint16_t kHeart = 0xF94A;
constexpr uint16_t kRain = 0x5D9F;
constexpr uint16_t kPupil = 0x0841;

constexpr char kLinePrefix[] = "companion_line_";
constexpr char kEggPrefix[] = "companion_egg_";
constexpr int kPetLines = 4;
constexpr uint16_t kFlyBody = 0xA514;
constexpr uint16_t kFlyWing = 0xC618;
constexpr uint8_t kPetMilestones[] = {10, 50, 100, 255};

int clamp(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

bool any_button(const engine::Input& input) {
  return input.pressed(platform::BTN_A) || input.pressed(platform::BTN_B) ||
         input.pressed(platform::BTN_MENU) || input.pressed(platform::BTN_UP) ||
         input.pressed(platform::BTN_DOWN) || input.pressed(platform::BTN_LEFT) ||
         input.pressed(platform::BTN_RIGHT);
}

// Il naso da gatto, un triangolo rosa a punta in giù tra gli occhi, con la bocca a "w" sotto.
void draw_nose(Canvas& c) {
  constexpr int x = Canvas::kWidth / 2;
  if (!c.touches(kNoseY - 2, 26)) return;
  c.fill_triangle(x - 12, kNoseY, x + 12, kNoseY, x, kNoseY + 12, kNose);
  c.fill_rect(x - 8, kNoseY + 2, 5, 2, kNoseLight);
  c.fill_rect(x - 1, kNoseY + 12, 2, 5, kMouth);
  c.fill_rect(x - 8, kNoseY + 17, 8, 2, kMouth);
  c.fill_rect(x, kNoseY + 17, 8, 2, kMouth);
  c.fill_rect(x - 10, kNoseY + 15, 2, 2, kMouth);
  c.fill_rect(x + 8, kNoseY + 15, 2, 2, kMouth);
}

}  // namespace

CompanionRoom::CompanionRoom(engine::SceneManager& scenes, engine::GameState& state, engine::Synth& synth,
                             StoryRoom& story)
    : StoryRoom(scenes, state, synth), story_(story) {
  for (std::size_t i = 0; i < gen::story::kLabelCount; ++i) {
    const char* name = gen::story::kLabels[i].name;
    if (std::strncmp(name, kLinePrefix, sizeof(kLinePrefix) - 1) == 0) ++line_count_;
    if (std::strncmp(name, kEggPrefix, sizeof(kEggPrefix) - 1) == 0) ++egg_count_;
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
  } else if (std::strcmp(name, "visit") == 0) {
    visit();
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

void CompanionRoom::visit() {
  // Si torna a camminare nella stanza centrale: la storia è finita, niente si ricomincia.
  story_.start_in("HUB", "start");
  switch_scene(&story_);
}

void CompanionRoom::pet() {
  set_mood(Mood::Content, 45);
  synth().play(gen::audio::sfx_purr);
  uint8_t& pets = state().counters[static_cast<std::size_t>(Counter::C_companion_pets)];
  if (pets < 255) ++pets;
  char label[32];
  for (std::size_t i = 0; i < std::size(kPetMilestones); ++i) {
    if (pets != kPetMilestones[i]) continue;
    engine::SavePoint home;
    std::snprintf(home.room, sizeof(home.room), "HUB");
    std::snprintf(home.spawn, sizeof(home.spawn), "start");
    engine::save_game(state(), home);
    std::snprintf(label, sizeof(label), "companion_pets_%d", static_cast<int>(i) + 1);
    run(label);
    return;
  }
  // Mentre si preme B a raffica (magari per l'easter egg) le fusa bastano: niente fumetti.
  if (pets % 5 != 0 || b_presses_ > 2) return;
  std::snprintf(label, sizeof(label), "companion_pet_%d",
                static_cast<int>((engine::lcg_next(random_) >> 8) % kPetLines) + 1);
  run(label);
}

void CompanionRoom::follow_finger(const engine::Input& input) {
  int x = 0, y = 0;
  if (!input.touching(x, y)) {
    last_x_ = -1;
    rub_ = 0;
    held_ticks_ = 0;
    return;
  }
  // Gli occhi seguono il dito, come un puntatore laser.
  // Il dito vince sul giro di sguardi e sul moscerino; e se resta appoggiato gli occhi felici
  // del tocco si riaprono, altrimenti lo sguardo che lo segue non si vedrebbe.
  ++held_ticks_;
  if (mood_ == Mood::LookAround || mood_ == Mood::Fly || (mood_ == Mood::Happy && held_ticks_ > 8)) {
    set_mood(Mood::Idle, 0);
  }
  look_ = clamp((x - Canvas::kWidth / 2) / 40, -3, 3);
  look_y_ = clamp((y - kEyeY) / 40, -2, 2);
  look_in_ = 60;
  idle_ticks_ = 0;
  // Mentre si gode una carezza le altre strofinate non contano: una carezza alla volta.
  if (on_eyes(x, y) && last_x_ >= 0 && mood_ != Mood::Content) {
    rub_ += std::abs(x - last_x_) + std::abs(y - last_y_);
    if (rub_ >= kRubForPet) {
      rub_ = 0;
      pet();
    }
  }
  last_x_ = x;
  last_y_ = y;
}

void CompanionRoom::count_presses(const engine::Input& input) {
  if (!input.pressed(platform::BTN_B) || mood_ == Mood::Rainbow) return;
  if (b_presses_ == 0 || ticks_ - b_since_ > kEggWindow) {
    b_presses_ = 0;
    b_since_ = ticks_;
  }
  if (++b_presses_ >= kEggPresses) {
    b_presses_ = 0;
    egg_pending_ = true;
  }
}

int CompanionRoom::egg_step() const {
  if (mood_ != Mood::Rainbow) return 0;
  // Va verso il viola e torna indietro, in una sfumatura sola.
  const int t = kEggTicks - mood_ticks_;
  return t < kEggTicks / 2 ? t : kEggTicks - t;
}

int CompanionRoom::draw_from(uint64_t& used, int count) {
  if (count <= 0) return 0;
  if (count > kMaxDeck) count = kMaxDeck;
  const uint64_t all = count == 64 ? ~uint64_t{0} : (uint64_t{1} << count) - 1;
  if ((used & all) == all) used = 0;
  int pick = static_cast<int>((engine::lcg_next(random_) >> 8) % static_cast<uint32_t>(count));
  while (used & (uint64_t{1} << pick)) pick = (pick + 1) % count;
  used |= uint64_t{1} << pick;
  return pick + 1;
}

void CompanionRoom::start_chatter() {
  if (line_count_ == 0) return;
  char label[32];
  std::snprintf(label, sizeof(label), "%s%d", kLinePrefix, draw_from(lines_used_, line_count_));
  run(label);
}

void CompanionRoom::start_activity() {
  const uint32_t r = engine::lcg_next(random_);
  activity_in_ = 30 * (6 + static_cast<int>((r >> 4) % 10));
  switch ((r >> 16) % 4) {
    case 0: set_mood(Mood::LookAround, 120); break;
    case 1:
      fly_from_left_ = (r >> 24) & 1;
      set_mood(Mood::Fly, kFlyTicks);
      break;
    case 2:
      // Un pisolino che finisce da solo; in carica niente sonno, nemmeno finto.
      if (platform::on_charger()) set_mood(Mood::LookAround, 120);
      else set_mood(Mood::Sleepy, 30 * 6);
      break;
    default: set_mood(Mood::SlowBlink, 36); break;
  }
}

void CompanionRoom::fly_position(int& x, int& y) const {
  const int t = kFlyTicks - mood_ticks_;
  const int across = -10 + t * (Canvas::kWidth + 20) / kFlyTicks;
  x = fly_from_left_ ? across : Canvas::kWidth - across;
  const int wave = (t * 5) % 80;
  y = 40 + (wave < 40 ? wave : 80 - wave) + t / 3;
}

void CompanionRoom::react(const engine::Input& input) {
  follow_finger(input);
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
    set_mood(Mood::Curious, 18);
    start_chatter();
  } else if (input.pressed(platform::BTN_B)) {
    pet();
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
  count_presses(input);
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
  if (egg_pending_) {
    egg_pending_ = false;
    set_mood(Mood::Rainbow, kEggTicks);
    return;
  }

  react(input);
  ++idle_ticks_;

  if (mood_ticks_ > 0 && --mood_ticks_ == 0) {
    if (mood_ == Mood::Curious) {
      set_mood(Mood::Happy, kHappyTicks);
    } else if (mood_ == Mood::Rainbow) {
      set_mood(Mood::Idle, 0);
      char label[32];
      std::snprintf(label, sizeof(label), "%s%d", kEggPrefix, draw_from(eggs_used_, egg_count_));
      run(label);
      return;
    } else if (mood_ == Mood::Fly && (engine::lcg_next(random_) >> 20) % 3 == 0) {
      set_mood(Mood::Happy, kHappyTicks);  // preso
    } else if (mood_ == Mood::Sleepy && idle_ticks_ <= kSleepyAfter) {
      blink_ticks_ = 5;  // il pisolino finisce con un battito di ciglia
      set_mood(Mood::Idle, 0);
    } else {
      set_mood(Mood::Idle, 0);
    }
  }
  if ((mood_ == Mood::Idle || mood_ == Mood::Sleepy || mood_ == Mood::Asleep) && mood_ticks_ == 0) update_sleep();
  if (mood_ == Mood::Idle && --activity_in_ <= 0) start_activity();
  if (mood_ == Mood::Fly) {
    int fx = 0, fy = 0;
    fly_position(fx, fy);
    look_ = clamp((fx - Canvas::kWidth / 2) / 50, -3, 3);
    look_y_ = clamp((fy - kEyeY) / 40, -2, 2);
    look_in_ = 30;
  } else if (mood_ == Mood::LookAround) {
    constexpr int kSweepX[] = {-3, 0, 3, 0};
    constexpr int kSweepY[] = {0, -2, 0, 2};
    const int k = (120 - mood_ticks_) / 30 % 4;
    look_ = kSweepX[k];
    look_y_ = kSweepY[k];
    look_in_ = 30;
  }

  if (--blink_in_ <= 0) {
    const uint32_t r = engine::lcg_next(random_);
    // Ogni tanto, invece di sbattere le palpebre, il battito lento dei gatti: vuol dire "ti voglio bene".
    if (mood_ == Mood::Idle && held_ticks_ == 0 && (r >> 20) % 5 == 0) {  // col dito appoggiato resta attento
      set_mood(Mood::SlowBlink, 36);
    } else {
      blink_ticks_ = 5;
    }
    blink_in_ = 75 + static_cast<int>((r >> 10) % 120);
  }
  if (blink_ticks_ > 0) --blink_ticks_;
  if (--look_in_ <= 0) {
    const uint32_t r = engine::lcg_next(random_);
    look_ = static_cast<int>((r >> 12) % 5) - 2;
    look_y_ = 0;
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
  // Attaccato al caricatore non deve risparmiare niente: occhi sempre aperti.
  if (platform::on_charger()) {
    if (mood_ == Mood::Asleep || (mood_ == Mood::Sleepy && mood_ticks_ == 0)) {
      set_mood(Mood::Idle, 0);
      platform::set_backlight(kAwakeLight);
    }
    return;
  }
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
  const bool content = mood_ == Mood::Content;
  const bool closed = mood_ == Mood::Asleep || blink_ticks_ > 0;
  const int step = egg_step();
  const uint16_t iris = engine::mix565(kIris, kEggIris, step, kEggTicks / 2);
  const uint16_t rim = engine::mix565(kRim, kEggRim, step, kEggTicks / 2);
  // open: quanta parte dell'occhio non è coperta dalla palpebra (1 tutto aperto).
  float open = mood_ == Mood::Sleepy ? 0.45f : 1.0f;
  if (mood_ == Mood::SlowBlink) open = std::abs(mood_ticks_ - 18) / 18.0f;
  // Pupilla larga pw e alta ph celle per lato: grande è un gatto contento di vederti,
  // piccola uno spaventato.
  int pw = 3, ph = 4;
  if (mood_ == Mood::Curious || mood_ == Mood::Rainbow) pw = 4, ph = 5;
  if (mood_ == Mood::Startled) pw = 1, ph = 2;
  int look = mood_ == Mood::Rain ? 0 : look_;
  if (mood_ == Mood::Curious) look = left ? 2 : -2;
  const int look_y = mood_ == Mood::Rain ? 0 : look_y_;

  for (int j = 0; j < kEyeH; ++j) {
    if (!c.touches(y0 + j * kCell, kCell)) continue;
    for (int i = 0; i < kEyeW; ++i) {
      const float nx = (i + 0.5f - kEyeW / 2.0f) / (kEyeW / 2.0f);
      const float ny = (j + 0.5f - kEyeH / 2.0f) / (kEyeH / 2.0f);
      uint16_t color = 0;
      if (happy) {
        // Occhi a "^": un arco sottile.
        const float arc = -0.35f + 0.9f * nx * nx;
        if (nx * nx < 0.8f && ny > arc - 0.25f && ny < arc + 0.15f) color = iris;
      } else if (content) {
        // Accarezzato: occhi chiusi all'ingiù, un sorriso.
        const float arc = 0.25f - 0.6f * nx * nx;
        if (nx * nx < 0.75f && ny > arc - 0.12f && ny < arc + 0.12f) color = rim;
      } else if (closed) {
        if (nx * nx < 0.85f && ny > -0.05f && ny < 0.15f) color = rim;
      } else {
        const float r = nx * nx + ny * ny;
        if (r <= 1.0f && ny >= 1.0f - 2.0f * open) {
          color = r > 0.78f ? rim : iris;
          const int di = i - kEyeW / 2 - look, dj = j - kEyeH / 2 - look_y;
          const bool in_pupil = di >= -pw && di < pw && dj >= -ph && dj < ph;
          const bool corner = (di == -pw || di == pw - 1) && (dj == -ph || dj == ph - 1);
          if (in_pupil && !corner) {
            color = kPupil;
            // Due riflessi dentro la pupilla: uno grande in alto a destra, uno piccolo in basso.
            if (open > 0.9f && pw >= 2) {
              if (di >= pw - 2 && dj >= -ph + 1 && dj <= -ph + 2) color = kShine;
              if (di == -pw && dj == ph - 2) color = kShine;
            }
          }
        }
      }
      if (color) c.fill_rect(x0 + i * kCell, y0 + j * kCell, kCell, kCell, color);
    }
  }
}

void CompanionRoom::draw_overlay(Canvas& c) {
  if (mood_ == Mood::Fly) {
    int fx = 0, fy = 0;
    fly_position(fx, fy);
    c.fill_rect(fx - 3, fy - 2, 7, 5, kFlyBody);
    c.fill_rect(fx + 3, fy - 1, 2, 3, kFlyBody);
    const int flap = ticks_ % 4 < 2 ? 0 : 2;
    c.fill_rect(fx - 4, fy - 6 + flap, 4, 3, kFlyWing);
    c.fill_rect(fx + 1, fy - 6 + flap, 4, 3, kFlyWing);
  }
  draw_eye(c, Canvas::kWidth / 2 - kEyeGap / 2, kEyeY, true);
  draw_eye(c, Canvas::kWidth / 2 + kEyeGap / 2, kEyeY, false);
  draw_nose(c);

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
