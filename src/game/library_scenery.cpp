#include "library_scenery.h"

#include "../engine/font.h"
#include "../engine/image.h"

namespace game {
namespace {

constexpr uint16_t kFloor = 0x3945;
constexpr uint16_t kSeam = 0x28E4;
constexpr uint16_t kGrain = 0x4145;
constexpr uint16_t kWall = 0x3105;
constexpr uint16_t kInk = 0x18C3;
constexpr uint16_t kWood = 0x59C6;
constexpr uint16_t kWoodLight = 0x938B;
constexpr uint16_t kWoodDark = 0x3944;
constexpr uint16_t kBrass = 0xB40D;
constexpr uint16_t kPaper = 0xE6D5;

void witness(engine::Canvas& canvas, int x, const char* letter) {
  if (!canvas.touches(128, 32)) return;
  engine::draw_image(canvas, gen::img::images_library_witness, x, 128);
  // Una targhetta pulita copre i segni del foglio dipinto, senza sovrapporre due alfabeti.
  canvas.fill_rect(x + 7, 131, 18, 16, kPaper);
  canvas.draw_rect(x + 7, 131, 18, 16, kBrass);
  const int width = engine::Font::text_width(letter);
  engine::Font::draw_text(canvas, x + 16 - width / 2, 135, letter, kInk);
}

void ledger(engine::Canvas& canvas, bool open) {
  if (!canvas.touches(64, 32)) return;
  engine::draw_image(canvas, open ? gen::img::images_library_ledger_open : gen::img::images_library_ledger_closed,
                     224, 64);
  if (!open) {
    canvas.draw_rect(244, 77, 5, 5, kBrass);
    canvas.fill_rect(242, 80, 9, 6, kBrass);
    canvas.fill_rect(246, 82, 1, 2, kInk);
  }
}

// Colore del dorso e iniziale per ogni libro, nell'ordine giusto: N, A, I, R, U.
struct Spine {
  uint16_t color;
  uint16_t letter_color;
  const char* letter;
};
constexpr Spine kSpines[5] = {
    {0x3AD5, kPaper, "N"}, {0xA945, kPaper, "A"}, {0x20E4, kPaper, "I"}, {0x33C8, kPaper, "R"}, {0xD547, kInk, "U"},
};

// I cinque libri coprono il ripiano alto del secondo scaffale (quello basso è dietro il Bibliotecario);
// chiuso, resta il disegno originale.
void name_shelf(engine::Canvas& canvas, const LibraryShelf& shelf) {
  if (!canvas.touches(12, 22)) return;
  for (uint8_t book : shelf.books) {
    if (book < 1 || book > 5) return;
  }
  canvas.fill_rect(206, 12, 135, 20, kInk);
  canvas.fill_rect(206, 32, 135, 2, kWoodLight);
  for (int i = 0; i < 5; ++i) {
    const Spine& spine = kSpines[shelf.books[i] - 1];
    const int x = 214 + i * 27;
    // Il libro sfilato sporge un po' verso l'alto, così si vede quale si sta spostando.
    const int y = shelf.held == i + 1 ? 12 : 15;
    canvas.fill_rect(x, y, 12, 17, spine.color);
    canvas.fill_rect(x + 10, y, 2, 17, kInk);
    canvas.fill_rect(x, y, 10, 1, kBrass);
    const int width = engine::Font::text_width(spine.letter);
    engine::Font::draw_text(canvas, x + (10 - width) / 2, y + 4, spine.letter, spine.letter_color);
  }
}

void lectern(engine::Canvas& canvas) {
  if (!canvas.touches(98, 30)) return;
  canvas.fill_rect(40, 124, 16, 3, kWoodDark);
  canvas.fill_rect(46, 110, 4, 15, kWood);
  canvas.fill_rect(35, 104, 26, 7, kWood);
  canvas.fill_rect(35, 104, 26, 1, kWoodLight);
  canvas.fill_rect(35, 110, 26, 1, kWoodDark);
  // Un file lunghissimo: tanti fogli, tante righe.
  canvas.fill_rect(37, 101, 22, 6, 0xBD2F);
  canvas.fill_rect(38, 99, 20, 6, kPaper);
  for (int y = 100; y < 105; y += 2) canvas.fill_rect(40, y, y == 104 ? 9 : 16, 1, kGrain);
}

}  // namespace

void draw_library_background(engine::Canvas& canvas, bool memory_1, const LibraryShelf& shelf) {
  canvas.fill(kFloor);
  for (int y = 64; y < 288; y += 32) {
    if (!canvas.touches(y, 32)) continue;
    canvas.fill_rect(32, y, 416, 1, kSeam);
    for (int x = 32; x < 448; x += 32) {
      const int grain_y = y + 8 + ((x / 32 + y / 32) % 3) * 5;
      canvas.fill_rect(x + 4, grain_y, 19, 1, kGrain);
      canvas.fill_rect(x + 10, grain_y + 3, 10, 1, kGrain);
    }
    for (int x = 32 + ((y / 32) % 2) * 48; x < 448; x += 96) {
      canvas.fill_rect(x, y + 1, 1, 31, kSeam);
    }
  }

  canvas.fill_rect(0, 0, 480, 64, kWall);
  canvas.fill_rect(0, 0, 32, 320, kWall);
  canvas.fill_rect(0, 0, 480, 3, kInk);
  canvas.fill_rect(29, 64, 3, 224, kWood);
  canvas.fill_rect(448, 64, 32, 96, kWoodDark);
  canvas.fill_rect(448, 224, 32, 96, kWoodDark);
  canvas.fill_rect(448, 64, 2, 96, kWood);
  canvas.fill_rect(448, 224, 2, 64, kWood);
  canvas.fill_rect(32, 288, 416, 32, kWall);
  canvas.fill_rect(32, 288, 416, 3, kWood);
  canvas.fill_rect(32, 288, 416, 1, kWoodLight);
  if (canvas.touches(296, 20)) {
    for (int x = 48; x < 448; x += 64) {
      canvas.draw_rect(x, 297, 48, 16, kWoodDark);
      canvas.fill_rect(x + 4, 301, 40, 1, kWood);
    }
  }

  engine::draw_image(canvas, gen::img::images_library_rug, 160, 192);
  engine::draw_image(canvas, gen::img::images_library_shelf, 32, 0);
  engine::draw_image(canvas, gen::img::images_library_shelf, 192, 0);
  // Risolto lo scaffale, i libri restano in ordine anche se i contatori sono di un salvataggio vecchio.
  name_shelf(canvas, memory_1 ? LibraryShelf{{1, 2, 3, 4, 5}, 0} : shelf);
  engine::draw_image(canvas, gen::img::images_library_shelf, 352, 0, {0, 0, 64, 64});
  // Bia resta sul ripiano alto; la scala di servizio è dall'altra parte della stanza.
  engine::draw_image(canvas, gen::img::images_library_high_shelf, 416, 0);
  engine::draw_image(canvas, gen::img::images_library_bookend, 352, 32);
  ledger(canvas, memory_1);
  witness(canvas, 96, "A");
  witness(canvas, 224, "B");
  witness(canvas, 352, "C");

  engine::draw_image(canvas, gen::img::images_library_log, 448, 64);
  canvas.fill_rect(452, 69, 24, 13, kPaper);
  canvas.draw_rect(452, 69, 24, 13, kBrass);
  engine::Font::draw_text(canvas, 455, 72, "LOG", kInk);
  engine::draw_image(canvas, gen::img::images_library_note, 448, 96);
  engine::draw_image(canvas, gen::img::images_library_return_slot, 448, 128);
  engine::draw_image(canvas, gen::img::images_library_catalogue, 448, 224);
  engine::draw_image(canvas, gen::img::images_library_cart, 32, 192);
  lectern(canvas);

  // Il pavimento attraversa il varco: nessuna anta o soglia sembra bloccare l'uscita.
  canvas.fill_rect(448, 160, 32, 64, kFloor);
  canvas.fill_rect(448, 192, 32, 1, kSeam);
  engine::draw_image(canvas, gen::img::images_library_exit, 448, 160);
  canvas.fill_rect(451, 161, 26, 13, kWoodDark);
  canvas.draw_rect(451, 161, 26, 13, kBrass);
  engine::Font::draw_text(canvas, 455, 164, "HUB", kPaper);
  canvas.fill_triangle(465, 201, 471, 205, 465, 209, kBrass);

  engine::draw_image(canvas, gen::img::images_library_lamp, 0, 96);
  engine::draw_image(canvas, gen::img::images_library_lamp, 448, 24);
  engine::draw_image(canvas, gen::img::images_library_ladder, 4, 216);
  engine::draw_image(canvas, gen::img::images_library_books, 64, 256);
  engine::draw_image(canvas, gen::img::images_library_books, 320, 256);

  const int motes[][2] = {{44, 109}, {53, 138}, {38, 158}, {169, 85}, {199, 111},
                         {308, 106}, {405, 122}, {412, 94}, {148, 235}, {337, 264}};
  for (const auto& mote : motes) {
    if (canvas.touches(mote[1], 1)) canvas.fill_rect(mote[0], mote[1], 1, 1, kWoodLight);
  }
}

}  // namespace game
