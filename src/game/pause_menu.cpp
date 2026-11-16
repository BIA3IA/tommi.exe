#include "pause_menu.h"

#include <iterator>

#include "../engine/font.h"
#include "../engine/image.h"
#include "../platform/wake_hold.h"

namespace game {
namespace {

using gen::story::Flag;

struct Item {
  Flag flag;
  const char* title;
  const char* image;
  const char* description;
};
constexpr Item kItems[] = {
    {Flag::F_cat_drawing, "POST-IT ROSA", "images/pink_cat_notes", "Un gatto triste. Poi uno felice."},
    {Flag::F_kuromi_kept, "KUROMI", "images/pink_kuromi_note", "Sei tornato indietro a prenderla."},
    {Flag::F_library_bookmark, "SEGNALIBRO", nullptr, "Una macchia a forma di zampa."},
    {Flag::F_station_ticket, "BIGLIETTO", nullptr, "Destinazione: CASA."},
};
constexpr int kItemCount = static_cast<int>(std::size(kItems));
static_assert(kItemCount <= engine::ChoiceMenu::kMaxOptions, "un oggetto per riga del menu");

// I colori di tommi.exe: il cuore arancione del gatto con la pausa viola di Bia.
constexpr const char* kPauseHeartRows[] = {
    ".##...##.", "####.####", "###+#+###", "###+#+###", ".##+#+##.", "..#####..", "...###...", "....#....",
};
constexpr engine::DialogBox::FrameStyle kPauseFrame = {kPauseHeartRows, 9, 8, 2, engine::DialogBox::kCatOrange,
                                                       engine::DialogBox::kCatPurple, engine::DialogBox::Border::Double, 2};
static_assert(engine::DialogBox::fits(kPauseFrame));

static_assert(platform::WakeHold::kHoldMs == 3000, "il testo di conferma dice 3 secondi");

void centered(engine::Canvas& canvas, const char* text, int y, int scale = 2) {
  engine::Font::draw_centered(canvas, 0, engine::Canvas::kWidth, y, text, TFT_WHITE, scale);
}

}  // namespace

void PauseMenu::open(const engine::GameState& state) {
  page_ = Page::Main;
  const char* sound = state.flag(Flag::F_audio_muted) ? "AUDIO: SPENTO" : "AUDIO: ATTIVO";
  const char* labels[] = {"RIPRENDI", "OGGETTI", sound, "DEEP SLEEP", "DISEGNI"};
  choices_.open(labels, 5, false, engine::DialogBox::Frame::Narrator, &kPauseFrame);
}

void PauseMenu::ask_sleep() {
  page_ = Page::Sleep;
  // Il no viene prima: un A di troppo non deve spegnere la console.
  const char* labels[] = {"NO", "DORMI"};
  choices_.open(labels, 2, false, engine::DialogBox::Frame::Narrator, &kPauseFrame);
}

void PauseMenu::show_items(const engine::GameState& state) {
  page_ = Page::Items;
  count_ = 0;
  const char* labels[kItemCount];
  for (int i = 0; i < kItemCount; ++i) {
    if (!state.flag(kItems[i].flag)) continue;
    items_[count_] = i;
    labels[count_++] = kItems[i].title;
  }
  choices_.open(labels, count_, false, engine::DialogBox::Frame::Narrator, &kPauseFrame);
}

PauseMenu::Action PauseMenu::update(const engine::Input& input, const engine::GameState& state) {
  if (input.pressed(platform::BTN_MENU)) {
    page_ = Page::Closed;
    return Action::Resume;
  }
  if (input.pressed(platform::BTN_B)) {
    if (page_ == Page::Item) show_items(state);
    else if (page_ == Page::Items || page_ == Page::Sleep) open(state);
    else {
      page_ = Page::Closed;
      return Action::Resume;
    }
    return Action::None;
  }
  int tx = 0, ty = 0;
  const bool tapped = input.clicked(tx, ty);
  if (page_ == Page::Item) {
    if (input.pressed(platform::BTN_A) || tapped) show_items(state);
    return Action::None;
  }
  if (page_ == Page::Items && count_ == 0) {
    if (input.pressed(platform::BTN_A) || tapped) open(state);
    return Action::None;
  }
  choices_.update(input);
  if (choices_.is_open()) return Action::None;
  if (page_ == Page::Items) {
    selected_item_ = items_[choices_.selected()];
    page_ = Page::Item;
  } else if (page_ == Page::Sleep) {
    if (choices_.selected() == 0) {
      open(state);
      return Action::None;
    }
    page_ = Page::Closed;
    return Action::Sleep;
  } else if (choices_.selected() == 0) {
    page_ = Page::Closed;
    return Action::Resume;
  } else if (choices_.selected() == 1) {
    show_items(state);
  } else if (choices_.selected() == 2) {
    return Action::ToggleSound;
  } else if (choices_.selected() == 4) {
    open(state);
    return Action::Draw;
  } else {
    ask_sleep();
  }
  return Action::None;
}

void PauseMenu::draw(engine::Canvas& canvas) const {
  canvas.fill(TFT_BLACK);
  if (page_ == Page::Item) {
    const auto& item = kItems[selected_item_];
    centered(canvas, item.title, 18);
    if (item.image) {
      if (const auto* image = gen::img::find(item.image)) {
        engine::draw_image(canvas, *image, (engine::Canvas::kWidth - image->width) / 2, 56);
      }
    }
    centered(canvas, item.description, 206);
    centered(canvas, "A / B: indietro", 282);
  } else if (page_ == Page::Sleep) {
    centered(canvas, "DEEP SLEEP", 36, 3);
    centered(canvas, "Sei sicuro?", 84);
    centered(canvas, "Per svegliarmi tieni premuto", 112);
    centered(canvas, "MENU per 3 secondi.", 134);
    centered(canvas, "Riparto dall'ultimo salvataggio.", 158);
    choices_.draw(canvas);
  } else {
    centered(canvas, page_ == Page::Main ? "PAUSA" : "OGGETTI", 36, 3);
    if (page_ == Page::Items && count_ == 0) centered(canvas, "Non hai ancora raccolto niente.", 132);
    centered(canvas, "B: indietro    MENU: riprendi", 184);
    choices_.draw(canvas);
  }
}

}  // namespace game
