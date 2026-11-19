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
  focus_ = kNew;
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
    focus_ = kButtons - 1;  // SALVA: A salva, come prima delle frecce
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
    focus_ = kNew;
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

// In alto quattro pulsanti, in basso al massimo uno: le frecce passano dall'uno all'altro.
DrawingScene::Button DrawingScene::button_at(int index) const {
  if (page_ == Page::Editor) {
    constexpr Button kEditor[] = {{16, 4, 96}, {128, 4, 96}, {240, 4, 96}, {352, 4, 112}, {352, 272, 112}};
    return kEditor[index];
  }
  constexpr Button kGallery[] = {{16, 4, 48}, {80, 4, 48}, {144, 4, 112}, {352, 4, 112}, {16, 272, 112}};
  return kGallery[index];
}

int DrawingScene::button_count() const {
  if (page_ == Page::Editor) return kButtons;
  const bool deletable = status_ == PostitAlbum::Status::Saved || status_ == PostitAlbum::Status::Damaged;
  return deletable ? kButtons : kButtons - 1;
}

void DrawingScene::press(int index) {
  if (page_ == Page::Editor) {
    if (index == 0) eraser_ = false;
    else if (index == 1) eraser_ = true;
    else if (index == 2) ask(Question::Clear);
    else if (index == 3) leave();
    else save_note();
  } else if (index == 0) {
    select((slot_ + PostitAlbum::kSlots - 1) % PostitAlbum::kSlots);
  } else if (index == 1) {
    select((slot_ + 1) % PostitAlbum::kSlots);
  } else if (index == 2) {
    start_new();
  } else if (index == 3) {
    leave();
  } else {
    ask(Question::Delete);
  }
}

void DrawingScene::move_focus(const engine::Input& input) {
  const int bottom = kButtons - 1;
  if (focus_ >= button_count()) focus_ = 0;
  if (input.pressed(platform::BTN_LEFT) && focus_ > 0 && focus_ < bottom) --focus_;
  if (input.pressed(platform::BTN_RIGHT) && focus_ < bottom - 1) ++focus_;
  if (input.pressed(platform::BTN_DOWN) && focus_ < bottom && button_count() == kButtons) focus_ = bottom;
  // Su torna al pulsante in alto dalla stessa parte di quello in basso.
  if (input.pressed(platform::BTN_UP) && focus_ == bottom) focus_ = page_ == Page::Editor ? bottom - 1 : 0;
}

void DrawingScene::update(const engine::Input& input) {
  if (finished_) return;
  // Qui i comandi partono appena il dito tocca: un dito sul touch resistivo resta giù troppo a
  // lungo, o trema troppo, per valere come click al rilascio.
  int x = 0, y = 0;
  const bool tapped = input.tapped(x, y);
  if (page_ == Page::Question) {
    const bool back = input.pressed(platform::BTN_B) || input.pressed(platform::BTN_MENU);
    // Il rilascio del tocco che ha aperto la domanda cadrebbe sul riquadro e risponderebbe NO.
    if (!back && !(tapped && choices_.touch(x, y))) choices_.update(input.without_click());
    if (!back && choices_.is_open()) return;
    const bool yes = !back && choices_.selected() == 1;
    page_ = question_ == Question::Delete ? Page::Gallery : Page::Editor;
    // Il riquadro copre il fondo del foglio: il dito che ha risposto non deve anche disegnare.
    contact_before_ = true;
    paper_gesture_ = false;
    if (!yes) return;
    if (question_ == Question::Discard) {
      dirty_ = false;
      finish();
    } else if (question_ == Question::Clear) {
      note_ = Postit{};
      dirty_ = true;
    } else if (album_.erase(slot_)) select(slot_);
    else message_ = "Eliminazione non riuscita. Riprova.";
    return;
  }
  if (input.pressed(platform::BTN_B) || input.pressed(platform::BTN_MENU)) {
    leave();
    return;
  }
  if (page_ == Page::Present) {
    if (tapped || input.pressed(platform::BTN_A)) finish();
    return;
  }
  if (page_ == Page::Editor) {
    stroke(input);
    if (tapped && inside(x, y, kLeft, kTop, Postit::kSize * kScale, Postit::kSize * kScale)) {
      note_.line((x - kLeft) / kScale, (y - kTop) / kScale, (x - kLeft) / kScale, (y - kTop) / kScale, !eraser_);
      dirty_ = true;
      message_ = "";
    }
  }
  if (tapped) {
    for (int i = 0; i < button_count(); ++i) {
      const Button b = button_at(i);
      if (!inside(x, y, b.x, b.y, b.width, 32)) continue;
      press(i);
      return;
    }
  }
  move_focus(input);
  if (input.pressed(platform::BTN_A)) press(focus_);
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
    if (button_count() == kButtons) button(canvas, 16, 272, 112, "ELIMINA");
    char label[32];
    std::snprintf(label, sizeof(label), "FOGLIO %d / %d", slot_ + 1, PostitAlbum::kSlots);
    Font::draw_text(canvas, 276, 12, label, kPink, 1);
    if (status_ == PostitAlbum::Status::Empty) Font::draw_centered(canvas, kLeft, 192, 136, "Spazio libero", TFT_BLACK, 1);
  }
  button(canvas, 352, 4, 112, "CHIUDI");
  if ((page_ == Page::Editor || page_ == Page::Gallery) && focus_ < button_count()) {
    // Il cursore delle frecce: una cornice bianca staccata dal pulsante.
    const Button b = button_at(focus_);
    canvas.draw_rect(b.x - 3, b.y - 3, b.width + 6, 38, TFT_WHITE);
    canvas.draw_rect(b.x - 2, b.y - 2, b.width + 4, 36, TFT_WHITE);
  }
  Font::draw_centered(canvas, 0, Canvas::kWidth, 310, message_, kPink, 1);
  if (page_ == Page::Question) {
    Font::draw_centered(canvas, 0, Canvas::kWidth, 176,
        question_ == Question::Discard ? "Esco senza salvare?" :
        question_ == Question::Clear ? "Cancello tutto il tratto?" : "Elimino questo foglio?", TFT_WHITE, 2);
    choices_.draw(canvas);
  }
}

}  // namespace game
