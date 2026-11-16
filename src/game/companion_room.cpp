#include "companion_room.h"

#include <cmath>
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

constexpr int kCell = 9;  // gli occhi sono pixel art: celle da 9 px
constexpr int kEyeW = 16;
constexpr int kEyeH = 14;
// Tra un occhio e l'altro c'è circa mezzo occhio, come in un muso di gatto vero.
constexpr int kEyeGap = 210;
constexpr int kNosePixel = 4;
constexpr int kNoseCols = 17;
constexpr int kNoseRows = 10;
constexpr int kNoseDrop = 44;  // il naso parte qui sotto il centro degli occhi, nell'incavo tra i due
constexpr int kFaceTop = -kEyeH * kCell / 2;
constexpr int kFaceBottom = kNoseDrop + kNoseRows * kNosePixel;
constexpr int kFaceCenterY = Canvas::kHeight / 2 - (kFaceTop + kFaceBottom) / 2;
constexpr int kBoxMargin = 6;
constexpr int kSlideTicks = 9;
static_assert(Canvas::kWidth / 2 - (kEyeGap + kEyeW * kCell) / 2 >= 48, "gli occhi restano dentro lo schermo");
static_assert(engine::DialogBox::box_y(false) - kBoxMargin - kFaceBottom + kFaceTop >= 40,
              "sopra il riquadro in basso il muso entra tutto");
static_assert(engine::DialogBox::box_y(true) + engine::DialogBox::kHeight + kBoxMargin - kFaceTop + kFaceBottom <=
                  Canvas::kHeight,
              "sotto il riquadro in alto il muso entra tutto");
constexpr int kHappyTicks = 40;
// Col dito si sbaglia di parecchi pixel: vale anche un tocco fuori dagli occhi o tra i due.
constexpr int kPetMargin = 32;
constexpr int kRubForPet = 140;  // pixel di strofinata per una carezza

bool on_eyes(int x, int y, int eye_y) {
  const int half_w = (kEyeGap + kEyeW * kCell) / 2 + kPetMargin;
  const int half_h = kEyeH * kCell / 2 + kPetMargin;
  return x >= Canvas::kWidth / 2 - half_w && x < Canvas::kWidth / 2 + half_w && y >= eye_y - half_h &&
         y < eye_y + half_h;
}

constexpr uint32_t kUnattended = 30 * 20;
constexpr uint8_t kAwakeLight = 255;
constexpr uint8_t kAsleepLight = 40;

constexpr uint16_t kIris = engine::DialogBox::kCatOrange;
constexpr uint16_t kRim = 0xC920;
constexpr uint16_t kEggIris = engine::DialogBox::kCatPurple;  // il viola di Bia
constexpr uint16_t kEggRim = 0x5810;
constexpr uint16_t kNose = 0x1082;
constexpr uint16_t kShine = 0xFFFC;
constexpr uint16_t kHeart = 0xF94A;
constexpr uint16_t kRain = 0x5D9F;
constexpr uint16_t kPupil = 0x0841;

constexpr char kLinePrefix[] = "companion_line_";
constexpr char kEggPrefix[] = "companion_egg_";
constexpr char kDizzyPrefix[] = "companion_dizzy_";
constexpr char kGrumpyPrefix[] = "companion_grumpy_";
// Non prende anche companion_pets_: dopo "pet" deve venire "_".
constexpr char kPetPrefix[] = "companion_pet_";
constexpr float kPi = 3.14159265f;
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

constexpr const char* kNoseShape[kNoseRows] = {
    "...###########...", "..#############..", ".###############.", "#################", "#################",
    ".###############.", "..#############..", "...###########...", ".....#######.....", "......#####......",
};

void draw_nose(Canvas& c, int y0) {
  constexpr int cols = kNoseCols, rows = kNoseRows;
  constexpr int x0 = Canvas::kWidth / 2 - cols * kNosePixel / 2;
  if (!c.touches(y0, rows * kNosePixel)) return;
  for (int r = 0; r < rows; ++r) {
    for (int k = 0; k < cols; ++k) {
      if (kNoseShape[r][k] != '#') continue;
      c.fill_rect(x0 + k * kNosePixel, y0 + r * kNosePixel, kNosePixel, kNosePixel, kNose);
    }
  }
}

}  // namespace

CompanionRoom::CompanionRoom(engine::SceneManager& scenes, engine::GameState& state, engine::Synth& synth,
                             StoryRoom& story)
    : StoryRoom(scenes, state, synth), story_(story) {
  face_y_ = slide_from_ = slide_to_ = kFaceCenterY;
  slide_tick_ = kSlideTicks;
  for (std::size_t i = 0; i < gen::story::kLabelCount; ++i) {
    const char* name = gen::story::kLabels[i].name;
    if (std::strncmp(name, kLinePrefix, sizeof(kLinePrefix) - 1) == 0) ++line_count_;
    if (std::strncmp(name, kEggPrefix, sizeof(kEggPrefix) - 1) == 0) ++egg_count_;
    if (std::strncmp(name, kDizzyPrefix, sizeof(kDizzyPrefix) - 1) == 0) ++dizzy_count_;
    if (std::strncmp(name, kGrumpyPrefix, sizeof(kGrumpyPrefix) - 1) == 0) ++grumpy_count_;
    if (std::strncmp(name, kPetPrefix, sizeof(kPetPrefix) - 1) == 0) ++pet_count_;
  }
}

void CompanionRoom::enter() {
  StoryRoom::enter();
  egg_dialogue_pending_ = false;
  start_in("VOID", "center");
  if (engine::Actor* tommi = find_actor("tommi")) tommi->visible = false;
  if (engine::Actor* bia = find_actor("bia")) bia->visible = false;
  idle_ticks_ = kUnattended;  // appena acceso non ha ancora visto nessuno
  chatter_in_ = 30 * 20;
  set_mood(Mood::Happy, 45);
  platform::set_backlight(kAwakeLight);
  face_y_ = slide_from_ = slide_to_ = face_target();
  slide_tick_ = kSlideTicks;
}

int CompanionRoom::face_target() const {
  bool box = true, on_top = false;
  if (choice_menu().is_open()) on_top = choice_menu().on_top();
  else if (dialog().is_open()) on_top = dialog().on_top();
  // Tra una battuta e l'altra il riquadro sparisce per un attimo, anche quando la prossima arriva da
  // un nuovo script (PARLA nel menu, il broncio): il muso resta dov'è.
  else if (script_running() || chatter_pending_ || grumpy_pending_) return slide_to_;
  else box = false;
  if (!box) return kFaceCenterY;
  return on_top ? engine::DialogBox::box_y(true) + engine::DialogBox::kHeight + kBoxMargin - kFaceTop
                : engine::DialogBox::box_y(false) - kBoxMargin - kFaceBottom;
}

// Ease-out cubico a tick interi: parte svelto e si posa piano, sempre nella stessa direzione.
void CompanionRoom::slide_face() {
  const int target = face_target();
  if (target != slide_to_) {
    slide_from_ = face_y_;
    slide_to_ = target;
    slide_tick_ = 0;
  }
  if (slide_tick_ >= kSlideTicks) return;
  const int left = kSlideTicks - ++slide_tick_;
  face_y_ = slide_to_ - (slide_to_ - slide_from_) * left * left * left / (kSlideTicks * kSlideTicks * kSlideTicks);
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
  } else if (std::strcmp(name, "deep_sleep") == 0) {
    platform::deep_sleep();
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
  if (pets % 5 != 0 || pet_count_ == 0) return;
  std::snprintf(label, sizeof(label), "%s%d", kPetPrefix,
                static_cast<int>((engine::lcg_next(random_) >> 8) % static_cast<uint32_t>(pet_count_)) + 1);
  run(label);
}

bool CompanionRoom::follow_finger(const engine::Input& input, bool gestures_allowed) {
  constexpr int kTapMaxTicks = 12;
  constexpr int kTapSlop = 18;
  constexpr int kStroke = 24;
  constexpr int kSpinRadius = 48;
  int x = 0, y = 0, tx = 0, ty = 0;
  const bool started = input.tapped(tx, ty);
  if (!input.touching(x, y)) {
    // Un tocco completo può arrivare tra due update, senza un frame col dito appoggiato.
    const bool short_tap = last_x_ < 0 ? started
                                       : gesture_ == Gesture::Tracking && held_ticks_ <= kTapMaxTicks &&
                                             max_x_ - min_x_ <= kTapSlop && max_y_ - min_y_ <= kTapSlop;
    last_x_ = -1;
    held_ticks_ = 0;
    return short_tap;
  }
  if (last_x_ < 0) {
    min_x_ = max_x_ = last_x_ = x;
    min_y_ = max_y_ = last_y_ = y;
    gesture_ = Gesture::Tracking;
    held_ticks_ = rub_ = stroke_axis_ = stroke_sign_ = stroke_reversals_ = 0;
    finger_turn_ = 0;
    finger_angle_valid_ = false;
  }
  ++held_ticks_;
  if (x < min_x_) min_x_ = x;
  if (x > max_x_) max_x_ = x;
  if (y < min_y_) min_y_ = y;
  if (y > max_y_) max_y_ = y;
  if (gestures_allowed) {
    if (mood_ == Mood::LookAround || mood_ == Mood::Fly || mood_ == Mood::SlowBlink ||
        ((mood_ == Mood::Happy || mood_ == Mood::Wink) && held_ticks_ > 8))
      set_mood(Mood::Idle, 0);
    look_ = clamp((x - Canvas::kWidth / 2) / 40, -3, 3);
    look_y_ = clamp((y - face_y_) / 40, -2, 2);
    look_in_ = 60;
    idle_ticks_ = 0;
    activity_in_ = 30 * 8;
  }

  if (gestures_allowed && gesture_ != Gesture::Pet && gesture_ != Gesture::Consumed) {
    const int dx = x - Canvas::kWidth / 2, dy = y - face_y_;
    if (dx * dx + dy * dy >= kSpinRadius * kSpinRadius) {
      const float angle = std::atan2(static_cast<float>(dy), static_cast<float>(dx));
      if (finger_angle_valid_) {
        float delta = angle - finger_angle_;
        if (delta > kPi) delta -= 2 * kPi;
        if (delta < -kPi) delta += 2 * kPi;
        if (std::fabs(delta) > kPi / 2)
          finger_turn_ = 0;
        else if (delta * finger_turn_ < 0 && std::fabs(delta) > 0.12f)
          finger_turn_ = delta;
        else
          finger_turn_ += delta;
        if (std::fabs(finger_turn_) >= kPi) gesture_ = Gesture::Spin;
        if (std::fabs(finger_turn_) >= 4 * kPi && mood_ != Mood::Dizzy) {
          get_dizzy();
          gesture_ = Gesture::Consumed;
        }
      }
      finger_angle_ = angle;
      finger_angle_valid_ = true;
    } else {
      finger_angle_valid_ = false;
      finger_turn_ = 0;
    }
  }

  if (gestures_allowed && gesture_ == Gesture::Tracking && on_eyes(x, y, face_y_) &&
      on_eyes(last_x_, last_y_, face_y_)) {
    const int span_x = max_x_ - min_x_, span_y = max_y_ - min_y_;
    if (stroke_axis_ == 0 && (span_x >= kStroke || span_y >= kStroke)) {
      stroke_axis_ = span_x >= span_y ? 1 : 2;
      stroke_peak_ = stroke_axis_ == 1 ? last_x_ : last_y_;
    }
    const int position = stroke_axis_ == 1 ? x : y;
    const int across = stroke_axis_ == 1 ? span_y : span_x;
    if (stroke_axis_ != 0 && across <= kStroke) {
      rub_ += std::abs(x - last_x_) + std::abs(y - last_y_);
      const int delta = position - stroke_peak_;
      if (stroke_sign_ == 0) {
        if (std::abs(delta) >= kStroke) {
          stroke_sign_ = delta > 0 ? 1 : -1;
          stroke_peak_ = position;
        }
      } else if (delta * stroke_sign_ > 0)
        stroke_peak_ = position;
      else if (std::abs(delta) >= kStroke) {
        stroke_sign_ = -stroke_sign_;
        stroke_peak_ = position;
        ++stroke_reversals_;
      }
      if (stroke_reversals_ >= 2 && rub_ >= kRubForPet && mood_ != Mood::Dizzy) {
        gesture_ = Gesture::Pet;
        pet();
      }
    }
  }
  last_x_ = x;
  last_y_ = y;
  return false;
}

void CompanionRoom::count_presses(const engine::Input& input) {
  if (!input.pressed(platform::BTN_DOWN) || mood_ == Mood::Rainbow) return;
  if (down_presses_ == 0 || ticks_ - down_since_ > kEggWindow) {
    down_presses_ = 0;
    down_since_ = ticks_;
  }
  if (++down_presses_ >= kEggPresses) {
    down_presses_ = 0;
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

void CompanionRoom::say_from(const char* prefix, int count, uint64_t& used) {
  if (count == 0) return;
  char label[32];
  std::snprintf(label, sizeof(label), "%s%d", prefix, draw_from(used, count));
  run(label);
}

void CompanionRoom::start_chatter() { say_from(kLinePrefix, line_count_, lines_used_); }

void CompanionRoom::get_dizzy() {
  dir_steps_ = 0;
  finger_turn_ = 0;
  set_mood(Mood::Dizzy, kDizzyTicks);
}

// Frecce in giro: ogni freccia a 90° dalla precedente, sempre nello stesso verso, senza pause.
void CompanionRoom::count_spin(int direction) {
  const int step = last_dir_ < 0 ? 0 : (direction - last_dir_ + 4) % 4;
  const int sign = step == 1 ? 1 : (step == 3 ? -1 : 0);
  if (sign != 0 && (dir_sign_ == 0 || sign == dir_sign_) && ticks_ - dir_at_ < 20) {
    dir_sign_ = sign;
    ++dir_steps_;
  } else {
    dir_sign_ = 0;
    dir_steps_ = 1;
  }
  last_dir_ = direction;
  dir_at_ = ticks_;
  if (dir_steps_ >= kSpinSteps) get_dizzy();
}

void CompanionRoom::count_tap() {
  if (taps_ == 0 || ticks_ - taps_since_ > kTapWindow) {
    taps_ = 0;
    taps_since_ = ticks_;
  }
  if (++taps_ >= kGrumpyTaps) {
    taps_ = 0;
    grumpy_pending_ = true;
    set_mood(Mood::Grumpy, 75);
  }
}

void CompanionRoom::start_activity() {
  const uint32_t r = engine::lcg_next(random_);
  activity_in_ = 30 * (6 + static_cast<int>((r >> 4) % 10));
  switch ((r >> 16) % 5) {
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
    case 3: set_mood(Mood::SlowBlink, 36); break;
    default: set_mood(Mood::Wink, 30); break;
  }
}

void CompanionRoom::fly_position(int& x, int& y) const {
  const int t = kFlyTicks - mood_ticks_;
  const int across = -10 + t * (Canvas::kWidth + 20) / kFlyTicks;
  x = fly_from_left_ ? across : Canvas::kWidth - across;
  const int wave = (t * 5) % 80;
  y = face_y_ - 110 + (wave < 40 ? wave : 80 - wave) + t / 3;
}

void CompanionRoom::react(const engine::Input& input) {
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
  } else {
    // Le frecce: guarda da quella parte, e se le giri in tondo gli gira la testa.
    constexpr platform::Button kDirs[] = {platform::BTN_UP, platform::BTN_RIGHT, platform::BTN_DOWN, platform::BTN_LEFT};
    constexpr int kLookX[] = {0, 3, 0, -3}, kLookY[] = {-2, 0, 2, 0};
    for (int d = 0; d < 4; ++d) {
      if (!input.pressed(kDirs[d])) continue;
      look_ = kLookX[d];
      look_y_ = kLookY[d];
      look_in_ = 60;
      if (mood_ != Mood::Dizzy) count_spin(d);
    }
  }
}

void CompanionRoom::update(const engine::Input& input) {
  apply_sound_setting();
  ++ticks_;
  slide_face();
  count_presses(input);
  const bool busy = script_running() || dialog().is_open() || choice_menu().is_open() || changing_room();
  const bool tapped = follow_finger(input, !busy);
  const engine::Input controls = tapped ? input.with_press(platform::BTN_A) : input;
  int tx = 0, ty = 0;
  const bool touch_active = input.touching(tx, ty) || tapped;
  const bool active = any_button(controls) || touch_active;
  if (active && (mood_ == Mood::Asleep || mood_ == Mood::Sleepy)) {
    gesture_ = Gesture::Consumed;
    platform::set_backlight(kAwakeLight);
    idle_ticks_ = 0;
    set_mood(Mood::Startled, 20);
    return;  // La prima interazione sveglia, senza rispondere a un dialogo rimasto aperto.
  }
  if (tapped) count_tap();
  if (busy) {
    idle_ticks_ = active ? 0 : idle_ticks_ + 1;
    update_sleep();
    if (mood_ == Mood::Asleep) return;
    if (idle_ticks_ > kUnattended && dialog().is_open() && dialog().page_complete()) dialog().close();
    StoryRoom::update(controls);
    if (egg_dialogue_pending_ && dialog().is_open()) {
      dialog().set_frame(engine::DialogBox::Frame::CatEgg);
      egg_dialogue_pending_ = false;
    }
    return;
  }
  if (grumpy_pending_) {
    grumpy_pending_ = false;
    say_from(kGrumpyPrefix, grumpy_count_, grumpy_used_);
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

  react(controls);
  ++idle_ticks_;

  if (mood_ticks_ > 0 && --mood_ticks_ == 0) {
    if (mood_ == Mood::Curious) {
      set_mood(Mood::Happy, kHappyTicks);
    } else if (mood_ == Mood::Rainbow) {
      set_mood(Mood::Idle, 0);
      char label[32];
      std::snprintf(label, sizeof(label), "%s%d", kEggPrefix, draw_from(eggs_used_, egg_count_));
      run(label);
      egg_dialogue_pending_ = true;
      return;
    } else if (mood_ == Mood::Dizzy) {
      set_mood(Mood::Idle, 0);
      say_from(kDizzyPrefix, dizzy_count_, dizzy_used_);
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
    look_y_ = clamp((fy - face_y_) / 40, -2, 2);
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

  // L'occhiolino chiude solo l'occhio sinistro (quello a sinistra dello schermo).
  const bool happy = mood_ == Mood::Happy || mood_ == Mood::Kiss || (mood_ == Mood::Wink && left);
  const bool dizzy = mood_ == Mood::Dizzy;
  const bool grumpy = mood_ == Mood::Grumpy;
  const bool content = mood_ == Mood::Content;
  const bool closed = mood_ == Mood::Asleep || (blink_ticks_ > 0 && mood_ != Mood::Dizzy);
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
  if (mood_ == Mood::Startled || grumpy) pw = 2, ph = 2;
  if (mood_ == Mood::Startled) pw = 1;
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
        // Accarezzato: archetti all'insù.
        const float arc = -0.25f + 0.65f * nx * nx;
        if (nx * nx < 0.75f && ny > arc - 0.12f && ny < arc + 0.12f) color = iris;
      } else if (closed) {
        if (nx * nx < 0.85f && ny > -0.05f && ny < 0.15f) color = rim;
      } else if (dizzy) {
        // Spirale che gira, come un gatto dei cartoni dopo una giostra.
        const float r = nx * nx + ny * ny;
        if (r <= 1.0f) {
          color = r > 0.78f ? rim : iris;
          const float turn = std::atan2(ny, nx) / (2 * kPi);
          const float s = std::sqrt(r) * 3.0f + turn + ticks_ / 12.0f;
          if (s - std::floor(s) < 0.4f && r < 0.7f) color = kPupil;
        }
      } else {
        const float r = nx * nx + ny * ny;
        // Imbronciato: la palpebra scende di traverso, più bassa verso il naso.
        const float lid = grumpy ? -0.15f + (left ? 0.45f : -0.45f) * nx : 1.0f - 2.0f * open;
        if (r <= 1.0f && grumpy && ny >= lid - 0.14f && ny < lid) color = rim;
        if (r <= 1.0f && ny >= lid) {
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
  draw_eye(c, Canvas::kWidth / 2 - kEyeGap / 2, face_y_, true);
  draw_eye(c, Canvas::kWidth / 2 + kEyeGap / 2, face_y_, false);
  draw_nose(c, face_y_ + kNoseDrop);

  const int top = face_y_ + kFaceTop;
  if (mood_ == Mood::Kiss) {
    engine::Font::draw_glyph(c, Canvas::kWidth / 2 - 12, face_y_ - 44 + (ticks_ / 6) % 4, 0x2661, kHeart, 4);
  }
  if (mood_ == Mood::Asleep) {
    const int t = static_cast<int>(ticks_ % 90);
    const int right = Canvas::kWidth / 2 + kEyeGap / 2;
    engine::Font::draw_text(c, right + 5 + t / 6, top - 10 - t / 3, "z", 0x8410, 2);
    engine::Font::draw_text(c, right + 25 + t / 9, top - 26 - t / 4, "z", 0x8410, 3);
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
