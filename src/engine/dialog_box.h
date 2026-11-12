#pragma once

#include <cstdint>

#include "../generated/images.h"
#include "canvas.h"
#include "input.h"
#include "text_layout.h"

namespace engine {

class DialogBox {
 public:
  static constexpr int kTextScale = 2;
  static constexpr int kX = 12;
  static constexpr int kWidth = 456;
  static constexpr int kHeight = 100;
  static constexpr int kBottomY = 208;
  static constexpr int kTopY = 12;
  static constexpr int kBorder = 4;

  static constexpr uint16_t kCatOrange = 0xFB20;
  static constexpr uint16_t kCatPurple = 0x9A5F;
  static constexpr int kCatTintTicks = 90;

  enum class Frame : uint8_t { Plain, Cat, CatEgg, Kiss, Rain, Mana, Bia, Librarian, Clockkeeper, Observer, System };

  // Il riquadro vuoto, condiviso con ChoiceMenu.
  static int box_y(bool on_top) { return on_top ? kTopY : kBottomY; }
  static void draw_frame(Canvas& canvas, int y, Frame frame = Frame::Plain, uint32_t ticks = 0);

  struct Line {
    const char* text = "";
    const gen::img::Image* portrait = nullptr;
    bool asterisk = true;
    int speed = 1;  // lettere per tick
    const char* cat_name = "";
    Frame frame = Frame::Plain;
  };

  void open(const Line& line);
  void close() { open_ = false; }
  void set_frame(Frame frame) { frame_ = frame; }
  void set_on_top(bool on_top) { on_top_ = on_top; }

  void update(const Input& input);
  void draw(Canvas& canvas) const;

  bool is_open() const { return open_; }
  bool page_complete() const;

  // Ultimo carattere apparso in questo tick, o 0. Serve alla voce.
  uint32_t letter_this_tick() const { return letter_this_tick_; }

 private:
  void reveal_next();

  TextLayout layout_;
  const gen::img::Image* portrait_ = nullptr;
  Frame frame_ = Frame::Plain;
  int default_speed_ = 1;
  bool open_ = false;
  bool on_top_ = false;
  int page_ = 0;
  int shown_ = 0;  // caratteri visibili nella pagina
  int wait_ = 0;   // tick di pausa prima del prossimo carattere
  uint32_t ticks_ = 0;
  uint32_t opened_at_ = 0;
  uint32_t letter_this_tick_ = 0;
};

}  // namespace engine
