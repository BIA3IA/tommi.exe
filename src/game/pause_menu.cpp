#include "pause_menu.h"

#include <cstring>

#include "../engine/font.h"
#include "../engine/image.h"

namespace game {
namespace {

struct Item {
  const char* flag;
  const char* title;
  const char* image;
  const char* description;
};
constexpr Item kItems[] = {
    {"cat_drawing", "POST-IT ROSA", "images/pink_cat_notes", "Un gatto triste. Poi uno felice."},
    {"kuromi_kept", "KUROMI", "images/pink_kuromi_note", "Sei tornato indietro a prenderla."},
    {"library_bookmark", "SEGNALIBRO", nullptr, "Una macchia a forma di zampa."},
    {"station_ticket", "BIGLIETTO", nullptr, "Destinazione: CASA."},
};

bool flag(const engine::GameState& state, const char* name) {
  for (std::size_t i = 0; i < gen::story::kFlagCount; ++i) {
    if (std::strcmp(gen::story::kFlagNames[i].name, name) == 0) return state.flags[gen::story::kFlagNames[i].id];
  }
  return false;
}

void centered(engine::Canvas& canvas, const char* text, int y, int scale = 2) {
  engine::Font::draw_text(canvas, (engine::Canvas::kWidth - engine::Font::text_width(text) * scale) / 2,
                         y, text, TFT_WHITE, scale);
}

}  // namespace

void PauseMenu::open(const engine::GameState& state) {
  page_ = Page::Main;
  const char* labels[] = {"RIPRENDI", "OGGETTI", flag(state, "audio_muted") ? "AUDIO: SPENTO" : "AUDIO: ATTIVO"};
  choices_.open(labels, 3, false);
}

void PauseMenu::show_items(const engine::GameState& state) {
  page_ = Page::Items;
  count_ = 0;
  const char* labels[4];
  for (int i = 0; i < 4; ++i) {
    if (!flag(state, kItems[i].flag)) continue;
    items_[count_] = i;
    labels[count_++] = kItems[i].title;
  }
  choices_.open(labels, count_, false);
}

PauseMenu::Action PauseMenu::update(const engine::Input& input, const engine::GameState& state) {
  if (input.pressed(platform::BTN_MENU)) {
    page_ = Page::Closed;
    return Action::Resume;
  }
  if (input.pressed(platform::BTN_B)) {
    if (page_ == Page::Item) show_items(state);
    else if (page_ == Page::Items) open(state);
    else {
      page_ = Page::Closed;
      return Action::Resume;
    }
    return Action::None;
  }
  if (page_ == Page::Item) {
    if (input.pressed(platform::BTN_A)) show_items(state);
    return Action::None;
  }
  if (page_ == Page::Items && count_ == 0) {
    if (input.pressed(platform::BTN_A)) open(state);
    return Action::None;
  }
  choices_.update(input);
  if (choices_.is_open()) return Action::None;
  if (page_ == Page::Items) {
    selected_item_ = items_[choices_.selected()];
    page_ = Page::Item;
  } else if (choices_.selected() == 0) {
    page_ = Page::Closed;
    return Action::Resume;
  } else if (choices_.selected() == 1) {
    show_items(state);
  } else {
    return Action::ToggleSound;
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
  } else {
    centered(canvas, page_ == Page::Main ? "PAUSA" : "OGGETTI", 36, 3);
    if (page_ == Page::Items && count_ == 0) centered(canvas, "Non hai ancora raccolto niente.", 132);
    centered(canvas, "B: indietro    MENU: riprendi", 184);
    choices_.draw(canvas);
  }
}

}  // namespace game
