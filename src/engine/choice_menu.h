#pragma once

#include <cstdint>

#include "canvas.h"
#include "dialog_box.h"
#include "input.h"

namespace engine {

// Le opzioni compaiono nello stesso riquadro dei dialoghi, con un cuore come cursore.
// Due opzioni stanno affiancate (sinistra/destra) se entrambe entrano nella loro colonna;
// altrimenti una sotto l'altra. Nel riquadro ci stanno quattro righe: con più opzioni
// la lista scorre insieme al cursore e due frecce dicono se ce ne sono altre sopra o sotto.
class ChoiceMenu {
 public:
  static constexpr int kMaxOptions = 8;
  static constexpr int kVisible = 4;

  // La cornice è quella della battuta che fa la domanda; lo stile, se c'è, vince sul frame.
  void open(const char* const* texts, int count, bool on_top, DialogBox::Frame frame = DialogBox::Frame::Plain,
            const DialogBox::FrameStyle* style = nullptr);
  void update(const Input& input);
  void draw(Canvas& canvas) const;

  bool is_open() const { return open_; }
  bool on_top() const { return on_top_; }
  // Indice dell'opzione confermata, valido quando il menu si è chiuso.
  int selected() const { return selected_; }
  // Prima opzione visibile nel riquadro.
  int first_visible() const { return first_; }
  DialogBox::Frame frame() const { return frame_; }
  const DialogBox::FrameStyle* style() const { return style_; }

 private:
  const char* texts_[kMaxOptions] = {};
  DialogBox::Frame frame_ = DialogBox::Frame::Plain;
  const DialogBox::FrameStyle* style_ = nullptr;
  int count_ = 0;
  int selected_ = 0;
  int first_ = 0;
  bool open_ = false;
  bool on_top_ = false;
  bool horizontal_ = false;
};

}  // namespace engine
