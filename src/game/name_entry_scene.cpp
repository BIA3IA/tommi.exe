#include "name_entry_scene.h"

#include <cstring>

#include "../engine/dialog_box.h"
#include "../engine/font.h"
#include "../generated/audio.h"

namespace game {

namespace {

using engine::Canvas;
using engine::Font;

constexpr int kColumns = 14;
constexpr int kRows = 6;
constexpr int kPitch = 32;
constexpr int kKeySize = 28;
constexpr int kLeft = (Canvas::kWidth - kColumns * kPitch) / 2 + 2;
constexpr int kTop = 118;
constexpr uint16_t kYellow = 0xFFE0;
constexpr int kFieldX = 120, kFieldY = 52, kFieldW = 240, kFieldH = 48;

constexpr char kLetters[] =
    "ABCDEFGHIJKLMN"
    "OPQRSTUVWXYZ"
    "abcdefghijklmn"
    "opqrstuvwxyz"
    "0123456789";

// Le righe della tastiera: maiuscole (14+12), minuscole (14+12), cifre, poi i tasti speciali.
struct Layout {
  NameEntryScene::Key keys[sizeof(kLetters) - 1 + 3];
  int count = 0;

  Layout() {
    const int row_starts[] = {0, 14, 26, 40, 52, 62};
    for (int i = 0; i < static_cast<int>(sizeof(kLetters)) - 1; ++i) {
      int row = 0;
      while (row < 4 && i >= row_starts[row + 1]) ++row;
      keys[count++] = {nullptr, kLetters[i], static_cast<uint8_t>(row),
                       static_cast<uint8_t>(i - row_starts[row]), 1};
    }
    keys[count++] = {"SPAZIO", ' ', 5, 0, 4};
    keys[count++] = {"CANC", 0, 5, 5, 4};
    keys[count++] = {"FATTO", 0, 5, 10, 4};
  }
};

const Layout& layout() {
  static const Layout l;
  return l;
}

int key_x(const NameEntryScene::Key& k) { return kLeft + k.col * kPitch; }
int key_y(const NameEntryScene::Key& k) { return kTop + k.row * kPitch; }
int key_w(const NameEntryScene::Key& k) { return k.width * kPitch - (kPitch - kKeySize); }

// Il tasto disegnato sotto il punto, -1 se il tocco cade tra un tasto e l'altro.
int key_at(int x, int y) {
  const Layout& l = layout();
  for (int i = 0; i < l.count; ++i) {
    const NameEntryScene::Key& k = l.keys[i];
    if (x >= key_x(k) && x < key_x(k) + key_w(k) && y >= key_y(k) && y < key_y(k) + kKeySize) return i;
  }
  return -1;
}

void draw_centered(Canvas& c, const char* text, int cx, int y, uint16_t color, int scale) {
  Font::draw_text(c, cx - Font::text_width(text) * scale / 2, y, text, color, scale);
}

}  // namespace

NameEntryScene::NameEntryScene(engine::SceneManager& scenes, engine::GameState& state, engine::Synth& synth)
    : scenes_(scenes), state_(state), synth_(synth) {}

bool NameEntryScene::normalize(char* name) {
  char* start = name;
  while (*start == ' ') ++start;
  int n = static_cast<int>(std::strlen(start));
  while (n > 0 && start[n - 1] == ' ') --n;
  std::memmove(name, start, static_cast<std::size_t>(n));
  name[n] = '\0';
  return n >= 1 && n <= kMaxLength;
}

void NameEntryScene::open(engine::Scene* back) {
  back_ = back;
  std::strncpy(text_, state_.cat_name, kMaxLength);
  text_[kMaxLength] = '\0';
  length_ = static_cast<int>(std::strlen(text_));
  key_ = 0;
  finished_ = false;
  scenes_.change(this);
}

void NameEntryScene::enter() { ticks_ = 0; }

const NameEntryScene::Key& NameEntryScene::selected() const { return layout().keys[key_]; }

void NameEntryScene::move(int dx, int dy) {
  const Layout& l = layout();
  const Key& from = selected();
  if (dx != 0) {
    const int next = key_ + dx;
    if (next >= 0 && next < l.count && l.keys[next].row == from.row) key_ = next;
    return;
  }
  const int row = from.row + dy;
  if (row < 0 || row >= kRows) return;
  // Nella riga sopra o sotto, il tasto più vicino in orizzontale.
  const int center = from.col * 2 + from.width;
  int best = key_;
  int best_distance = 1000;
  for (int i = 0; i < l.count; ++i) {
    if (l.keys[i].row != row) continue;
    const int c = l.keys[i].col * 2 + l.keys[i].width;
    const int distance = c > center ? c - center : center - c;
    if (distance < best_distance) {
      best = i;
      best_distance = distance;
    }
  }
  key_ = best;
}

void NameEntryScene::press(const Key& key) {
  if (key.value != 0) {
    if (length_ < kMaxLength) {
      text_[length_++] = key.value;
      text_[length_] = '\0';
      synth_.play(gen::audio::sfx_select);
    } else {
      synth_.play(gen::audio::sfx_error);
    }
    return;
  }
  if (std::strcmp(key.label, "CANC") == 0) {
    if (length_ > 0) text_[--length_] = '\0';
    return;
  }
  char candidate[kMaxLength + 1];
  std::memcpy(candidate, text_, sizeof(candidate));
  if (!normalize(candidate)) {
    synth_.play(gen::audio::sfx_error);
    return;
  }
  std::memcpy(state_.cat_name, candidate, sizeof(candidate));
  synth_.play(gen::audio::sfx_confirm);
  finished_ = true;
  scenes_.change(back_);
}

void NameEntryScene::update(const engine::Input& input) {
  ++ticks_;
  if (finished_) return;
  int tx = 0, ty = 0;
  if (input.tapped(tx, ty)) {
    const int hit = key_at(tx, ty);
    if (hit >= 0) {
      key_ = hit;
      press(selected());
      return;
    }
  }
  const int before = key_;
  if (input.pressed(platform::BTN_LEFT)) move(-1, 0);
  if (input.pressed(platform::BTN_RIGHT)) move(1, 0);
  if (input.pressed(platform::BTN_UP)) move(0, -1);
  if (input.pressed(platform::BTN_DOWN)) move(0, 1);
  if (key_ != before) synth_.play(gen::audio::sfx_select);
  if (input.pressed(platform::BTN_B) && length_ > 0) text_[--length_] = '\0';
  if (input.pressed(platform::BTN_A)) press(selected());
}

void NameEntryScene::draw(Canvas& c) {
  c.fill(TFT_BLACK);
  draw_centered(c, "DAI UN NOME AL TUO GATTO", Canvas::kWidth / 2, 16, TFT_WHITE, 2);

  // Si dà il nome al gatto: il suo bordo, e le zampe fuori dal campo per non stringere il testo.
  const engine::DialogBox::FrameStyle cat = engine::DialogBox::frame_style(engine::DialogBox::Frame::Cat);
  engine::DialogBox::draw_border(c, kFieldX, kFieldY, kFieldW, kFieldH, cat);
  const int paw_w = cat.width * 2, paw_h = cat.height * 2;
  const int paw_y = kFieldY + (kFieldH - paw_h) / 2;
  engine::DialogBox::draw_motif(c, kFieldX - 16 - paw_w, paw_y, cat, 2);
  engine::DialogBox::draw_motif(c, kFieldX + kFieldW + 16, paw_y, cat, 2);
  char shown[kMaxLength + 2];
  std::memcpy(shown, text_, static_cast<std::size_t>(length_));
  const bool cursor = length_ < kMaxLength && (ticks_ / 15) % 2 == 0;
  shown[length_] = cursor ? '_' : '\0';
  shown[length_ + 1] = '\0';
  draw_centered(c, shown, Canvas::kWidth / 2, 66, TFT_WHITE, 3);

  const Layout& l = layout();
  for (int i = 0; i < l.count; ++i) {
    const Key& k = l.keys[i];
    if (!c.touches(key_y(k), kKeySize)) continue;
    const bool on = i == key_;
    if (on) c.draw_rect(key_x(k) - 2, key_y(k) - 2, key_w(k) + 4, kKeySize + 4, kYellow);
    char single[2] = {k.value, '\0'};
    const char* label = k.label ? k.label : single;
    draw_centered(c, label, key_x(k) + key_w(k) / 2, key_y(k) + 8, on ? kYellow : TFT_WHITE, 2);
  }
}

}  // namespace game
