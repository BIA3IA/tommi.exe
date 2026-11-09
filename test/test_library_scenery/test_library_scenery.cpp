#include <unity.h>

#include <cstdio>
#include <cstdlib>
#include <vector>

#include "game/library_scenery.h"

namespace {

using Frame = std::vector<uint16_t>;

Frame render(bool solved, int band_height = 32, const game::LibraryShelf& shelf = {}) {
  Frame frame(engine::Canvas::kWidth * engine::Canvas::kHeight);
  LGFX_Sprite band;
  band.setColorDepth(16);
  band.createSprite(engine::Canvas::kWidth, band_height);
  for (int top = 0; top < engine::Canvas::kHeight; top += band_height) {
    engine::Canvas canvas(band, top);
    game::draw_library_background(canvas, solved, shelf);
    game::draw_library_objects(canvas, 0, 321, solved);
    for (int y = top; y < top + band_height; ++y) {
      for (int x = 0; x < engine::Canvas::kWidth; ++x) frame[y * engine::Canvas::kWidth + x] = canvas.row(y)[x];
    }
  }
  return frame;
}

void snapshot(const Frame& frame, const char* name) {
  const char* directory = std::getenv("TOMMI_FRAMES");
  if (!directory) return;
  char path[256];
  std::snprintf(path, sizeof(path), "%s/%s.ppm", directory, name);
  FILE* file = std::fopen(path, "wb");
  TEST_ASSERT_NOT_NULL(file);
  std::fprintf(file, "P6\n480 320\n255\n");
  for (uint16_t pixel : frame) {
    const uint16_t value = (pixel >> 8) | (pixel << 8);
    const unsigned char rgb[] = {static_cast<unsigned char>((value >> 11) << 3),
                                 static_cast<unsigned char>(((value >> 5) & 63) << 2),
                                 static_cast<unsigned char>((value & 31) << 3)};
    std::fwrite(rgb, 1, sizeof(rgb), file);
  }
  std::fclose(file);
}

}  // namespace

void setUp() {}
void tearDown() {}

void test_memory_opens_the_ledger_without_changing_other_objects() {
  const auto locked = render(false);
  const auto opened = render(true);
  int changed = 0;
  for (int y = 0; y < engine::Canvas::kHeight; ++y) {
    for (int x = 0; x < engine::Canvas::kWidth; ++x) {
      if (locked[y * 480 + x] == opened[y * 480 + x]) continue;
      // Oltre al registro cambia solo lo scaffale dei nomi, che a memoria presa è in ordine.
      const bool ledger = x >= 224 && x < 256 && y >= 64 && y < 96;
      const bool name_shelf = x >= 206 && x < 341 && y >= 12 && y < 34;
      TEST_ASSERT_TRUE(ledger || name_shelf);
      ++changed;
    }
  }
  TEST_ASSERT_GREATER_THAN(100, changed);
  TEST_ASSERT_NOT_EQUAL(locked[70 * 480 + 233], opened[70 * 480 + 233]);
  snapshot(locked, "library_scenery_locked");
  snapshot(opened, "library_scenery_open");
}

bool only_in_name_shelf(const Frame& a, const Frame& b, int& changed) {
  changed = 0;
  for (int y = 0; y < engine::Canvas::kHeight; ++y) {
    for (int x = 0; x < engine::Canvas::kWidth; ++x) {
      if (a[y * 480 + x] == b[y * 480 + x]) continue;
      if (x < 206 || x >= 341 || y < 12 || y >= 34) return false;
      ++changed;
    }
  }
  return true;
}

void test_name_shelf_shows_the_order_and_the_book_in_hand() {
  const game::LibraryShelf closed;
  const game::LibraryShelf alphabetical{{2, 1, 4, 5, 3}, 0};
  const game::LibraryShelf held{{2, 1, 4, 5, 3}, 3};
  const game::LibraryShelf ordered{{1, 2, 3, 4, 5}, 0};
  const auto before = render(false, 32, closed);
  const auto shuffled = render(false, 32, alphabetical);
  const auto lifted = render(false, 32, held);
  const auto sorted = render(false, 32, ordered);
  int changed = 0;
  TEST_ASSERT_TRUE(only_in_name_shelf(before, shuffled, changed));
  TEST_ASSERT_GREATER_THAN(1000, changed);
  TEST_ASSERT_TRUE(only_in_name_shelf(shuffled, lifted, changed));
  TEST_ASSERT_GREATER_THAN(0, changed);
  TEST_ASSERT_TRUE(only_in_name_shelf(shuffled, sorted, changed));
  TEST_ASSERT_GREATER_THAN(0, changed);
  // Ogni dorso ha il suo colore: il primo posto passa dal rosso di A al blu di N.
  TEST_ASSERT_NOT_EQUAL(shuffled[30 * 480 + 216], sorted[30 * 480 + 216]);
  TEST_ASSERT_EQUAL_HEX16(sorted[30 * 480 + 216], render(true, 32, alphabetical)[30 * 480 + 216]);
  // Un contatore fuori scala (salvataggio rovinato) lascia il disegno originale.
  TEST_ASSERT_TRUE(before == render(false, 32, game::LibraryShelf{{2, 3, 9, 4, 5}, 0}));
  snapshot(shuffled, "library_shelf_alphabetical");
  snapshot(lifted, "library_shelf_held");
  snapshot(sorted, "library_shelf_solved");
}

void test_rendering_is_pure_and_identical_across_band_sizes() {
  const game::LibraryShelf held{{2, 1, 4, 5, 3}, 2};
  for (bool solved : {false, true}) {
    const auto reference = render(solved, 320, held);
    TEST_ASSERT_TRUE(reference == render(solved, 32, held));
    TEST_ASSERT_TRUE(reference == render(solved, 64, held));
    TEST_ASSERT_TRUE(reference == render(solved, 320, held));
  }
}

void test_east_passage_is_open_floor_between_wall_signs() {
  const auto frame = render(false);
  // Il pavimento della stanza continua identico nel varco, fino al bordo dello schermo.
  TEST_ASSERT_EQUAL_HEX16(frame[170 * 480 + 440], frame[170 * 480 + 470]);
  TEST_ASSERT_EQUAL_HEX16(frame[170 * 480 + 440], frame[214 * 480 + 476]);
  // Sopra e sotto il varco c'è il muro, non pavimento.
  TEST_ASSERT_NOT_EQUAL(frame[170 * 480 + 470], frame[300 * 480 + 470]);
  TEST_ASSERT_NOT_EQUAL(frame[170 * 480 + 470], frame[85 * 480 + 463]);
}

// Oltre il bordo dei muri ovest, sud ed est (sotto il varco) non si disegna niente.
void test_nothing_is_drawn_beyond_the_walls() {
  for (bool solved : {false, true}) {
    const auto frame = render(solved);
    const uint16_t void_color = frame[0];
    auto empty = [&](int x0, int y0, int x1, int y1) {
      for (int y = y0; y < y1; ++y) {
        for (int x = x0; x < x1; ++x) {
          if (frame[y * 480 + x] != void_color) return false;
        }
      }
      return true;
    };
    TEST_ASSERT_TRUE(empty(0, 0, 29, 320));
    TEST_ASSERT_TRUE(empty(0, 291, 480, 320));
    TEST_ASSERT_TRUE(empty(451, 224, 480, 320));
    TEST_ASSERT_TRUE(empty(448, 0, 480, 64));
  }
}


// L'indizio da guardare: dietro i libri il legno è scuro per l'altezza del libro che c'era.
// Si vede solo sopra un libro più basso o nel posto del libro sfilato; i titoli non ci sono.
void test_shelf_back_shows_where_the_books_used_to_stand() {
  const game::LibraryShelf alphabetical{{2, 1, 4, 5, 3}, 0};
  const game::LibraryShelf held{{2, 1, 4, 5, 3}, 3};
  const game::LibraryShelf ordered{{1, 2, 3, 4, 5}, 0};
  const auto shuffled = render(false, 32, alphabetical);
  const auto lifted = render(false, 32, held);
  const auto sorted = render(false, 32, ordered);
  auto at = [](const Frame& f, int x, int y) { return f[y * 480 + x]; };
  const int top = 17;  // sopra un libro basso, dentro la sagoma di uno alto
  auto slot = [](int i) { return 214 + i * 27 + 5; };
  const uint16_t panel = at(shuffled, 214 + 12 + 6, top);
  // Partenza A N R U Y: N e R (bassi) stanno dove c'erano A e Y (alti), e la sagoma spunta.
  const uint16_t shadow = at(shuffled, slot(1), top);
  TEST_ASSERT_NOT_EQUAL(panel, shadow);
  TEST_ASSERT_EQUAL_HEX16(shadow, at(shuffled, slot(2), top));
  // Sopra un libro alto la sagoma non si vede: lì c'è il dorso.
  TEST_ASSERT_NOT_EQUAL(shadow, at(shuffled, slot(0), top));
  TEST_ASSERT_NOT_EQUAL(panel, at(shuffled, slot(0), top));
  // Sfilato il nero dal posto 5 (dove stava il giallo, alto) la sagoma è intera.
  const game::LibraryShelf held_last{{2, 1, 4, 5, 3}, 5};
  const auto empty_last = render(false, 32, held_last);
  TEST_ASSERT_EQUAL_HEX16(shadow, at(empty_last, slot(4), top));
  TEST_ASSERT_EQUAL_HEX16(shadow, at(empty_last, slot(4), 30));
  // Il posto 3 vuoto: stava il nero, alto.
  TEST_ASSERT_EQUAL_HEX16(shadow, at(lifted, slot(2), top));
  // In ordine non resta nessuna sagoma scoperta: al posto 1 (blu, basso) sopra c'è solo fondo chiaro.
  TEST_ASSERT_EQUAL_HEX16(panel, at(sorted, slot(0), top));
  for (int i = 0; i < 5; ++i) TEST_ASSERT_NOT_EQUAL(shadow, at(sorted, slot(i), top));
  // Le iniziali compaiono solo a memoria presa: prima i dorsi in ordine sono diversi dal disegno risolto.
  TEST_ASSERT_FALSE(sorted == render(true, 32, ordered));
  snapshot(empty_last, "library_shelf_shadow");
}

// L'ora del blackout si legge solo sull'orologio a palette, sul terzo scaffale.
void test_stopped_clock_is_drawn_with_its_cord() {
  const auto frame = render(false);
  const uint16_t paper = frame[99 * 480 + 57];
  int digits = 0;
  for (int y = 16; y < 27; ++y) {
    for (int x = 403; x < 433; ++x) digits += frame[y * 480 + x] == paper;
  }
  TEST_ASSERT_GREATER_THAN(20, digits);
  // Il filo: un pixel scuro sotto l'orologio, sul ripiano basso, uguale con o senza memoria.
  TEST_ASSERT_EQUAL_HEX16(frame[45 * 480 + 432], render(true)[45 * 480 + 432]);
  TEST_ASSERT_NOT_EQUAL(frame[45 * 480 + 431], frame[45 * 480 + 432]);
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_memory_opens_the_ledger_without_changing_other_objects);
  RUN_TEST(test_name_shelf_shows_the_order_and_the_book_in_hand);
  RUN_TEST(test_rendering_is_pure_and_identical_across_band_sizes);
  RUN_TEST(test_east_passage_is_open_floor_between_wall_signs);
  RUN_TEST(test_nothing_is_drawn_beyond_the_walls);
  RUN_TEST(test_shelf_back_shows_where_the_books_used_to_stand);
  RUN_TEST(test_stopped_clock_is_drawn_with_its_cord);
  return UNITY_END();
}
