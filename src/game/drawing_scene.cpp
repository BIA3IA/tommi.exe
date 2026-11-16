#include "drawing_scene.h"

#include <cstdio>

#include "../engine/font.h"

namespace game {
namespace {
using engine::Canvas;
using engine::Font;
using gen::story::Flag;
using gen::story::Counter;
constexpr uint16_t kPink = 0xFC98;
constexpr uint16_t kFold = 0xE36F;
constexpr int kLeft = 144, kTop = 48, kScale = 2;

bool inside(int x, int y, int left, int top, int width, int height) {
  return x >= left && x < left + width && y >= top && y < top + height;
}

void button(Canvas& canvas, int x, int y, int width, const char* label, bool selected = false) {
  canvas.fill_rect(x, y, width, 32, selected ? kPink : TFT_BLACK);
  canvas.draw_rect(x, y, width, 32, kPink);
  Font::draw_centered(canvas, x, width, y + 10, label, selected ? TFT_BLACK : kPink, 1);
}
}  // namespace

void DrawingScene::begin(engine::Scene* back) {
  back_ = back;
  finished_ = false;
  quest_ = dirty_ = eraser_ = contact_before_ = paper_gesture_ = false;
  last_x_ = last_y_ = -1;
  message_ = "";
  scenes_.change(this);
}

void DrawingScene::open(engine::Scene* back) {
  begin(back);
  select(0);
}

void DrawingScene::open_new(engine::Scene* back) {
  begin(back);
  quest_ = true;
  select(0);
  start_new();
}

void DrawingScene::open_present(engine::Scene* back, int slot) {
  begin(back);
  select(slot);
  page_ = Page::Present;
}

void DrawingScene::select(int slot) {
  slot_ = slot;
  note_ = Postit{};
  status_ = album_.read(slot, note_);
  page_ = Page::Gallery;
  dirty_ = false;
  message_ = status_ == PostitAlbum::Status::Damaged ? "Foglio danneggiato. Puoi eliminarlo." :
             status_ == PostitAlbum::Status::Error ? "Non riesco a leggere questo foglio." : "";
}

void DrawingScene::start_new() {
  Postit existing;
  for (int i = 0; i < PostitAlbum::kSlots; ++i) {
    if (album_.read(i, existing) != PostitAlbum::Status::Empty) continue;
    slot_ = i;
    note_ = Postit{};
    page_ = Page::Editor;
    dirty_ = eraser_ = false;
    contact_before_ = paper_gesture_ = false;
    last_x_ = last_y_ = -1;
    message_ = "";
    return;
  }
  message_ = "Nessuno spazio libero. Elimina un foglio.";
}

void DrawingScene::finish() {
  finished_ = true;
  scenes_.change(back_);
}

void DrawingScene::ask(Question question) {
  question_ = question;
  page_ = Page::Question;
  const char* options[] = {"NO", "SI"};
  choices_.open(options, 2, false, engine::DialogBox::Frame::Bia);
  contact_before_ = paper_gesture_ = false;
  last_x_ = last_y_ = -1;
}

void DrawingScene::leave() {
  if (page_ == Page::Editor && dirty_) ask(Question::Discard);
  else if (page_ == Page::Editor && !quest_) select(slot_);
  else finish();
}

void DrawingScene::save_note() {
  if (note_.empty()) {
    message_ = "Disegna qualcosa prima di salvare.";
    return;
  }
  if (!album_.write(slot_, note_)) {
    message_ = "Salvataggio non riuscito. Il disegno resta qui.";
    return;
  }
  dirty_ = false;
  if (quest_) {
    state_.flag(Flag::F_postit_drawn) = true;
    state_.counters[static_cast<int>(Counter::C_postit_slot)] = slot_ + 1;
    finish();
  } else {
    select(slot_);
    message_ = "Salvato.";
  }
}

void DrawingScene::stroke(const engine::Input& input) {
  int x = 0, y = 0;
  const bool contact = input.contacting(x, y);
  const bool on_paper = inside(x, y, kLeft, kTop, Postit::kSize * kScale, Postit::kSize * kScale);
  if (contact && !contact_before_) paper_gesture_ = on_paper;
  if (contact && paper_gesture_ && on_paper) {
    x = (x - kLeft) / kScale;
    y = (y - kTop) / kScale;
    note_.line(last_x_ < 0 ? x : last_x_, last_y_ < 0 ? y : last_y_, x, y, !eraser_);
    last_x_ = x; last_y_ = y;
    dirty_ = true;
    message_ = "";
  } else last_x_ = last_y_ = -1;
  if (!contact) paper_gesture_ = false;
  contact_before_ = contact;
}

void DrawingScene::update(const engine::Input& input) {
  if (finished_) return;
  if (page_ == Page::Question) {
    const bool back = input.pressed(platform::BTN_B) || input.pressed(platform::BTN_MENU);
    if (!back) choices_.update(input);
    if (!back && choices_.is_open()) return;
    const bool yes = !back && choices_.selected() == 1;
    page_ = question_ == Question::Delete ? Page::Gallery : Page::Editor;
    if (!yes) return;
    if (question_ == Question::Discard) {
      dirty_ = false;
      if (quest_) finish();
      else select(slot_);
    } else if (question_ == Question::Clear) {
      note_ = Postit{};
      dirty_ = true;
    } else if (album_.erase(slot_)) select(slot_);
    else message_ = "Eliminazione non riuscita. Riprova.";
    return;
  }
  int x = 0, y = 0;
  const bool clicked = input.clicked(x, y);
  if (input.pressed(platform::BTN_B) || input.pressed(platform::BTN_MENU) ||
      (clicked && inside(x, y, 352, 4, 112, 32))) {
    leave();
    return;
  }
  if (page_ == Page::Present) {
    if (clicked || input.pressed(platform::BTN_A)) finish();
    return;
  }
  if (page_ == Page::Editor) {
    stroke(input);
    if (clicked && inside(x, y, kLeft, kTop, 192, 192)) {
      note_.line((x - kLeft) / kScale, (y - kTop) / kScale,
                 (x - kLeft) / kScale, (y - kTop) / kScale, !eraser_);
      dirty_ = true;
      message_ = "";
    }
    if (clicked && inside(x, y, 16, 4, 96, 32)) eraser_ = false;
    else if (clicked && inside(x, y, 128, 4, 96, 32)) eraser_ = true;
    else if (clicked && inside(x, y, 240, 4, 96, 32)) ask(Question::Clear);
    else if (input.pressed(platform::BTN_A) || (clicked && inside(x, y, 352, 272, 112, 32))) save_note();
  } else {
    if (input.pressed(platform::BTN_LEFT) || (clicked && inside(x, y, 16, 4, 48, 32)))
      select((slot_ + PostitAlbum::kSlots - 1) % PostitAlbum::kSlots);
    else if (input.pressed(platform::BTN_RIGHT) || (clicked && inside(x, y, 80, 4, 48, 32)))
      select((slot_ + 1) % PostitAlbum::kSlots);
    else if (input.pressed(platform::BTN_A) || (clicked && inside(x, y, 144, 4, 112, 32))) start_new();
    else if (clicked && inside(x, y, 16, 272, 112, 32) &&
             (status_ == PostitAlbum::Status::Saved || status_ == PostitAlbum::Status::Damaged)) ask(Question::Delete);
  }
}

void DrawingScene::draw(Canvas& canvas) {
  canvas.fill(TFT_BLACK);
  const bool editor = page_ == Page::Editor || (page_ == Page::Question && question_ != Question::Delete);
  canvas.fill_rect(kLeft - 12 + 4, kTop - 8 + 4, 216, 216, 0x2104);
  canvas.fill_rect(kLeft - 12, kTop - 8, 216, 216, kPink);
  canvas.fill_rect(kLeft - 12, kTop - 8, 216, 16, kFold);
  canvas.fill_triangle(kLeft + 188, kTop + 208, kLeft + 204, kTop + 192, kLeft + 188, kTop + 192, kFold);
  for (int y = 0; y < Postit::kSize; ++y) {
    if (!canvas.touches(kTop + y * kScale, kScale)) continue;
    for (int x = 0; x < Postit::kSize; ++x)
      if (note_.ink(x, y)) canvas.fill_rect(kLeft + x * kScale, kTop + y * kScale, kScale, kScale, TFT_BLACK);
  }
  if (editor) {
    button(canvas, 16, 4, 96, "PENNA", !eraser_);
    button(canvas, 128, 4, 96, "GOMMA", eraser_);
    button(canvas, 240, 4, 96, "PULISCI");
    button(canvas, 352, 272, 112, "SALVA");
    Font::draw_text(canvas, 16, 274, quest_ ? "Un gatto per Bia." : "Un foglio tutto tuo.", kPink, 1);
  } else if (page_ != Page::Present) {
    button(canvas, 16, 4, 48, "<");
    button(canvas, 80, 4, 48, ">");
    button(canvas, 144, 4, 112, "NUOVO");
    if (status_ == PostitAlbum::Status::Saved || status_ == PostitAlbum::Status::Damaged)
      button(canvas, 16, 272, 112, "ELIMINA");
    char label[32];
    std::snprintf(label, sizeof(label), "FOGLIO %d / %d", slot_ + 1, PostitAlbum::kSlots);
    Font::draw_text(canvas, 276, 12, label, kPink, 1);
    if (status_ == PostitAlbum::Status::Empty) Font::draw_centered(canvas, kLeft, 192, 136, "Spazio libero", TFT_BLACK, 1);
  }
  button(canvas, 352, 4, 112, "CHIUDI");
  Font::draw_centered(canvas, 0, Canvas::kWidth, 310, message_, kPink, 1);
  if (page_ == Page::Question) {
    Font::draw_centered(canvas, 0, Canvas::kWidth, 176,
        question_ == Question::Discard ? "Esco senza salvare?" :
        question_ == Question::Clear ? "Cancello tutto il tratto?" : "Elimino questo foglio?", TFT_WHITE, 2);
    choices_.draw(canvas);
  }
}

}  // namespace game
