#include "library_scenery.h"

#include "../engine/font.h"
#include "../engine/image.h"

namespace game {
namespace {

constexpr uint16_t kFloor = 0x3945;
constexpr uint16_t kSeam = 0x28E4;
constexpr uint16_t kGrain = 0x4145;
constexpr uint16_t kInk = 0x18C3;
constexpr uint16_t kWood = 0x59C6;
constexpr uint16_t kWoodLight = 0x938B;
constexpr uint16_t kWoodDark = 0x3944;
constexpr uint16_t kBrass = 0xB40D;
constexpr uint16_t kPaper = 0xE6D5;
constexpr uint16_t kVoid = 0x18A3;
constexpr uint16_t kMat = 0x3886;
// Il fondo dello scaffale scolorito dagli anni; dove stavano i libri è rimasto scuro.
constexpr uint16_t kFaded = 0x8389;
// Il blu del cartellone in stazione.
constexpr uint16_t kPoliBlue = 0x12D6;
constexpr uint16_t kPoliLight = 0x54BC;
constexpr uint16_t kPoliDark = 0x09CF;

void witness(engine::Canvas& canvas, int x, const char* letter) {
  if (!canvas.touches(128, 32)) return;
  engine::draw_image(canvas, gen::img::images_library_witness, x, 128);
  // Il foglio pulito è 22×18 (x+5, y+6): la maiuscola a scala 2 è 10×14 e parte 2 px sotto `y`.
  const int width = engine::Font::text_width(letter) * 2 - 2;
  engine::Font::draw_text(canvas, x + 16 - width / 2, 134, letter, kInk, 2);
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

// Dorso, altezza e iniziale di ogni libro, nell'ordine giusto: N, A, Y, R, U.
struct Spine {
  uint16_t color;
  uint16_t letter_color;
  const char* letter;
  int height;
};
constexpr int kTall = 17;
constexpr int kShort = 12;
constexpr Spine kSpines[5] = {
    {0x3AD5, kPaper, "N", kShort}, {0xA945, kPaper, "A", kTall}, {0x20E4, kPaper, "Y", kTall},
    {0x33C8, kPaper, "R", kShort}, {0xD547, kInk, "U", kTall},
};
constexpr int kShelfBottom = 32;

int book_x(int slot) { return 214 + slot * 27; }

// I cinque libri coprono il ripiano alto del secondo scaffale (quello basso è dietro il Bibliotecario);
// chiuso, resta il disegno originale. È l'indizio da guardare: la sagoma scura di ogni posto ha
// l'altezza del libro che ci stava, e si vede sopra un libro più basso o col posto vuoto.
// Le iniziali compaiono solo a scaffale risolto, sennò l'anagramma di NAYRU basterebbe.
void name_shelf(engine::Canvas& canvas, const LibraryShelf& shelf, bool solved) {
  if (!canvas.touches(12, 22)) return;
  for (uint8_t book : shelf.books) {
    if (book < 1 || book > 5) return;
  }
  canvas.fill_rect(206, 12, 135, 20, kFaded);
  canvas.fill_rect(206, 32, 135, 2, kWoodLight);
  for (int i = 0; i < 5; ++i) {
    const int x = book_x(i);
    canvas.fill_rect(x, kShelfBottom - kSpines[i].height, 12, kSpines[i].height, kWoodDark);
  }
  for (int i = 0; i < 5; ++i) {
    if (shelf.held == i + 1) continue;
    const Spine& spine = kSpines[shelf.books[i] - 1];
    const int x = book_x(i);
    const int y = kShelfBottom - spine.height;
    canvas.fill_rect(x, y, 12, spine.height, spine.color);
    canvas.fill_rect(x + 10, y, 2, spine.height, kInk);
    canvas.fill_rect(x, y, 10, 1, kBrass);
    if (solved) {
      const int width = engine::Font::text_width(spine.letter);
      engine::Font::draw_text(canvas, x + (10 - width) / 2, y + 2, spine.letter, spine.letter_color);
    } else {
      canvas.fill_rect(x + 2, y + 4, 6, 3, kGrain);
    }
  }
}

// Orologio a palette fermo all'ora del blackout: l'ora è solo nel disegno, il filo dice che va a
// corrente. Le palette tengono l'ultima cifra mostrata, a differenza di una sveglia digitale.
void stopped_clock(engine::Canvas& canvas) {
  if (!canvas.touches(12, 48)) return;
  constexpr int x = 400, y = 13, w = 36, h = 17;
  canvas.fill_rect(x, y, w, h, kWoodDark);
  canvas.draw_rect(x, y, w, h, kWood);
  canvas.fill_rect(x + 3, y + 3, w - 6, h - 6, kInk);
  const int width = engine::Font::text_width("09:12") - 1;
  engine::Font::draw_text(canvas, x + (w - width) / 2, y + 5, "09:12", kPaper);
  // Il filo scende dietro il ripiano basso fino alla presa sul pavimento.
  canvas.fill_rect(x + w - 4, y + h, 1, 58 - (y + h), kInk);
  canvas.fill_rect(x + w - 4, 58, 5, 1, kInk);
  canvas.fill_rect(x + w, 56, 3, 4, kPaper);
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

// Lo zerbino sulla soglia dice dove porta il varco senza chiuderlo.
void doormat(engine::Canvas& canvas) {
  if (!canvas.touches(180, 26)) return;
  canvas.fill_rect(452, 180, 25, 26, kMat);
  canvas.draw_rect(452, 180, 25, 26, kBrass);
  const int width = engine::Font::text_width("HUB") - 1;
  engine::Font::draw_text(canvas, 464 - width / 2, 183, "HUB", kPaper);
  canvas.fill_triangle(461, 195, 468, 198, 461, 201, kBrass);
}

// Sulla parete est, sotto il varco, come i cartelli sopra: gli scaffali non lasciano altro muro libero.
void polinetwork_plaque(engine::Canvas& canvas) {
  constexpr int x = 453, y = 236;
  if (!canvas.touches(y - 6, 38)) return;
  canvas.fill_rect(x + 11, y - 6, 2, 2, kBrass);
  for (int i = 0; i < 5; ++i) {
    canvas.fill_rect(x + 10 - i * 2, y - 4 + i, 2, 1, kBrass);
    canvas.fill_rect(x + 12 + i * 2, y - 4 + i, 2, 1, kBrass);
  }
  canvas.fill_rect(x, y, 24, 32, kWoodDark);
  canvas.draw_rect(x + 1, y + 1, 22, 30, kWood);
  canvas.fill_rect(x + 1, y + 1, 22, 1, kWoodLight);
  // Il logo è blu: su fondo blu resterebbe solo il bordo, quindi sta sulla carta.
  canvas.fill_rect(x + 2, y + 2, 20, 18, kPaper);
  engine::draw_image(canvas, gen::img::images_polinetwork_logo_16, x + 4, y + 3);
  canvas.fill_rect(x + 2, y + 20, 20, 10, kPoliBlue);
  canvas.fill_rect(x + 2, y + 20, 20, 1, kPoliLight);
  canvas.fill_rect(x + 2, y + 29, 20, 1, kPoliDark);
  engine::Font::draw_centered(canvas, x, 24, y + 21, "IT", kPaper);
}

}  // namespace

void draw_library_background(engine::Canvas& canvas, bool memory_1, const LibraryShelf& shelf) {
  canvas.fill(kVoid);
  canvas.fill_rect(32, 64, 416, 224, kFloor);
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

  // Come nel HUB: dei muri laterali e di quello sud si vede solo il bordo superiore,
  // la faccia c'è solo a nord. Il varco est lascia passare il pavimento.
  canvas.fill_rect(448, 160, 32, 64, kFloor);
  canvas.fill_rect(448, 192, 32, 1, kSeam);
  canvas.fill_rect(29, 64, 3, 227, kWood);
  canvas.fill_rect(29, 288, 422, 3, kWood);
  canvas.fill_rect(448, 64, 3, 96, kWood);
  canvas.fill_rect(448, 224, 3, 67, kWood);
  canvas.fill_rect(448, 160, 7, 4, kWoodLight);
  canvas.fill_rect(448, 220, 7, 4, kWoodLight);

  engine::draw_image(canvas, gen::img::images_library_rug, 160, 192);
  engine::draw_image(canvas, gen::img::images_library_shelf, 32, 0);
  engine::draw_image(canvas, gen::img::images_library_shelf, 192, 0);
  // Risolto lo scaffale, i libri restano in ordine anche se i contatori sono di un salvataggio vecchio.
  name_shelf(canvas, memory_1 ? LibraryShelf{{1, 2, 3, 4, 5}, 0} : shelf, memory_1);
  // Il terzo scaffale è largo 96 px: inizio e fine del PNG, così chiude con la sua colonna.
  engine::draw_image(canvas, gen::img::images_library_shelf, 352, 0, {0, 0, 64, 64});
  engine::draw_image(canvas, gen::img::images_library_shelf, 384, 0, {96, 0, 64, 64});
  engine::draw_image(canvas, gen::img::images_library_bookend, 352, 32);
  stopped_clock(canvas);

  engine::draw_image(canvas, gen::img::images_library_log, 448, 64);
  const int log_width = engine::Font::text_width("LOG") - 1;
  engine::Font::draw_text(canvas, 464 - log_width / 2, 76, "LOG", kInk);
  engine::draw_image(canvas, gen::img::images_library_note, 448, 96);
  engine::draw_image(canvas, gen::img::images_library_return_slot, 448, 128);
  doormat(canvas);
  polinetwork_plaque(canvas);
  // Lo schedario sta in piedi in mezzo alla sala: l'ombra lo appoggia sul pavimento.
  if (canvas.touches(254, 4)) canvas.fill_rect(350, 254, 36, 4, kSeam);

  const int motes[][2] = {{44, 109}, {53, 138}, {38, 158}, {169, 85}, {199, 111},
                         {308, 106}, {405, 122}, {412, 94}, {148, 235}, {337, 264}};
  for (const auto& mote : motes) {
    if (canvas.touches(mote[1], 1)) canvas.fill_rect(mote[0], mote[1], 1, 1, kWoodLight);
  }
}

void draw_library_objects(engine::Canvas& canvas, int min_y, int max_y, bool memory_1) {
  const auto at = [=](int y) { return y >= min_y && y < max_y; };
  if (at(96)) ledger(canvas, memory_1);
  if (at(128)) lectern(canvas);
  if (at(160)) {
    witness(canvas, 96, "A");
    witness(canvas, 224, "B");
    witness(canvas, 352, "C");
  }
  if (at(224)) engine::draw_image(canvas, gen::img::images_library_cart, 32, 192);
  if (at(256)) engine::draw_image(canvas, gen::img::images_library_catalogue, 352, 192);
}

}  // namespace game
