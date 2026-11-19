#pragma once

#include <cstdint>

#include "canvas.h"
#include "dialog_box.h"
#include "input.h"

namespace engine {

// Le opzioni compaiono nello stesso riquadro dei dialoghi, con un cuore come cursore.
// Due opzioni stanno affiancate (sinistra/destra); da cinque a otto vanno in due colonne,
// da leggere dall'alto in basso. Tutto questo solo se ogni etichetta entra nella sua colonna:
// altrimenti una sotto l'altra, e oltre le quattro righe del riquadro la lista scorre insieme
// al cursore, con due frecce che dicono se ce ne sono altre sopra o sotto.
class ChoiceMenu {
 public:
  static constexpr int kMaxOptions = 8;
  static constexpr int kVisible = 4;

  // La cornice è quella della battuta che fa la domanda; lo stile, se c'è, vince sul frame.
  void open(const char* const* texts, int count, bool on_top, DialogBox::Frame frame = DialogBox::Frame::Plain,
            const DialogBox::FrameStyle* style = nullptr);
  void update(const Input& input);
  // Un tocco in (x, y): sceglie l'opzione o scorre la lista; false se cade fuori dal riquadro.
  bool touch(int x, int y);
  void draw(Canvas& canvas) const;
  // Chiude senza scegliere: selected() resta quello che era.
  void close() { open_ = false; }

  bool is_open() const { return open_; }
  bool on_top() const { return on_top_; }
  // Indice dell'opzione confermata, valido quando il menu si è chiuso.
  int selected() const { return selected_; }
  // Prima opzione visibile nel riquadro.
  int first_visible() const { return first_; }
  DialogBox::Frame frame() const { return frame_; }
  const DialogBox::FrameStyle* style() const { return style_; }

 private:
  enum class Layout : uint8_t { List, Row, Columns };

  // Righe occupate nel riquadro.
  int rows() const;
  // Riga e colonna di un'opzione.
  int row_of(int i) const;
  int column_of(int i) const;

  const char* texts_[kMaxOptions] = {};
  DialogBox::Frame frame_ = DialogBox::Frame::Plain;
  const DialogBox::FrameStyle* style_ = nullptr;
  int count_ = 0;
  int selected_ = 0;
  int first_ = 0;
  bool open_ = false;
  bool on_top_ = false;
  Layout layout_ = Layout::List;
};

}  // namespace engine
