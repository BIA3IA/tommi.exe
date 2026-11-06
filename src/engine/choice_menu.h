#pragma once

#include <cstdint>

#include "canvas.h"
#include "input.h"

namespace engine {

// Le opzioni compaiono nello stesso riquadro dei dialoghi, con un cuore come cursore.
// Due opzioni stanno affiancate (sinistra/destra) se entrambe entrano nella loro colonna;
// altrimenti, come con tre o quattro, una sotto l'altra.
class ChoiceMenu {
 public:
  static constexpr int kMaxOptions = 4;

  void open(const char* const* texts, int count, bool on_top);
  void update(const Input& input);
  void draw(Canvas& canvas) const;

  bool is_open() const { return open_; }
  // Indice dell'opzione confermata, valido quando il menu si è chiuso.
  int selected() const { return selected_; }

 private:
  const char* texts_[kMaxOptions] = {};
  int count_ = 0;
  int selected_ = 0;
  bool open_ = false;
  bool on_top_ = false;
  bool horizontal_ = false;
};

}  // namespace engine
