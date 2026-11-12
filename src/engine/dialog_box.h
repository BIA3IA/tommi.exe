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

  // Plain è il riquadro bianco del motore: il gioco usa sempre una cornice a tema.
  enum class Frame : uint8_t {
    Plain, Cat, CatEgg, Kiss, Rain, Mana, Bia, Librarian, Clockkeeper, Observer, System, Narrator
  };

  // Tutti i bordi stanno nei 6 pixel esterni del riquadro.
  enum class Border : uint8_t { Jagged, Stepped, Dashed, Double, Riveted, Wavy, Scroll };

  // Il motivo si ripete in alto e in basso: '#' nel colore, '+' nell'accento, il resto nero.
  struct FrameStyle {
    const char* const* rows;
    uint8_t width, height, scale;
    uint16_t color, accent;  // accento 0: niente '+' e bordi a tinta unica
    Border border;
    uint8_t count;  // 2 ai lati, 3 anche al centro
  };

  // Oltre, il motivo toccherebbe il ritratto (da y 18) o la prima riga di testo (y 20).
  static constexpr int kMaxMotifW = 40;
  static constexpr int kMaxMotifH = 16;
  // Constexpr: le tabelle la usano in uno static_assert, così una riga troppo corta non compila.
  static constexpr bool fits(const FrameStyle& style) {
    if (!style.rows || style.scale < 1 || style.width < 1 || style.height < 1) return false;
    if (style.width * style.scale > kMaxMotifW || style.height * style.scale > kMaxMotifH) return false;
    if (style.count != 2 && style.count != 3) return false;
    for (int row = 0; row < style.height; ++row) {
      for (int col = 0; col < style.width; ++col) {
        if (!style.rows[row][col]) return false;
      }
      if (style.rows[row][style.width]) return false;
    }
    return true;
  }

  // I motivi di un lato: ChoiceMenu toglie quelli che finirebbero sotto le sue righe.
  static constexpr uint8_t kMotifLeft = 1, kMotifRight = 2, kMotifCenter = 4, kAllMotifs = 7;

  // Il riquadro vuoto, condiviso con ChoiceMenu.
  static constexpr int box_y(bool on_top) { return on_top ? kTopY : kBottomY; }
  static void draw_frame(Canvas& canvas, int y, Frame frame = Frame::Plain, uint32_t ticks = 0);
  static void draw_frame(Canvas& canvas, int y, const FrameStyle& style, uint8_t motifs = kAllMotifs);
  // Plain non ha uno stile: chiederlo dà quello del narratore.
  static FrameStyle frame_style(Frame frame, uint32_t ticks = 0);
  static int motif_x(const FrameStyle& style, uint8_t slot);
  // Per riquadri di altre misure, come il campo del nome.
  static void draw_border(Canvas& canvas, int x, int y, int w, int h, const FrameStyle& style);
  static void draw_motif(Canvas& canvas, int x, int y, const FrameStyle& style, int scale = 0);

  struct Line {
    const char* text = "";
    const gen::img::Image* portrait = nullptr;
    bool asterisk = true;
    int speed = 1;  // lettere per tick
    const char* cat_name = "";
    Frame frame = Frame::Plain;
    const FrameStyle* style = nullptr;  // se c'è, vince su frame
  };

  void open(const Line& line);
  void close() { open_ = false; }
  void set_frame(Frame frame) {
    frame_ = frame;
    style_ = nullptr;
  }
  Frame frame() const { return frame_; }
  const FrameStyle* style() const { return style_; }
  void set_on_top(bool on_top) { on_top_ = on_top; }
  bool on_top() const { return on_top_; }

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
  const FrameStyle* style_ = nullptr;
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
