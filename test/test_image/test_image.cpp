#include <unity.h>

#include "engine/image.h"

namespace {

// Immagine 2×4: righe di colori diversi, l'ultima colonna trasparente sulla prima riga.
const uint16_t kPalette[] = {0, 0x1111, 0x2222, 0x3333, 0x4444};
const uint8_t kPixels[] = {
    1, 0,
    2, 2,
    3, 3,
    4, 4,
};
const gen::img::Image kImage = {2, 4, 2, 4, 1, 4, 100, nullptr, 0, kPalette, kPixels};

struct Band {
  LGFX_Sprite sprite;
  explicit Band(int height) {
    sprite.setColorDepth(16);
    sprite.createSprite(engine::Canvas::kWidth, height);
    sprite.fillScreen(0);
  }
  uint16_t at(int x, int y) { return static_cast<uint16_t*>(sprite.getBuffer())[y * engine::Canvas::kWidth + x]; }
};

}  // namespace

void setUp() {}
void tearDown() {}

void test_image_split_across_two_bands() {
  Band upper(32), lower(32);
  engine::Canvas a(upper.sprite, 0), b(lower.sprite, 32);
  engine::draw_image(a, kImage, 10, 30);
  engine::draw_image(b, kImage, 10, 30);

  TEST_ASSERT_EQUAL_HEX16(0x1111, upper.at(10, 30));
  TEST_ASSERT_EQUAL_HEX16(0, upper.at(11, 30));  // trasparente
  TEST_ASSERT_EQUAL_HEX16(0x2222, upper.at(11, 31));
  TEST_ASSERT_EQUAL_HEX16(0x3333, lower.at(10, 0));
  TEST_ASSERT_EQUAL_HEX16(0x4444, lower.at(11, 1));
  TEST_ASSERT_EQUAL_HEX16(0, lower.at(10, 2));
}

void test_scaled_and_flipped() {
  Band band(32);
  engine::Canvas c(band.sprite, 0);
  engine::draw_image(c, kImage, 0, 0, {}, true, 2);
  TEST_ASSERT_EQUAL_HEX16(0, band.at(0, 0));  // la colonna trasparente ora è a sinistra
  TEST_ASSERT_EQUAL_HEX16(0, band.at(1, 1));
  TEST_ASSERT_EQUAL_HEX16(0x1111, band.at(2, 0));
  TEST_ASSERT_EQUAL_HEX16(0x1111, band.at(3, 1));
  TEST_ASSERT_EQUAL_HEX16(0x4444, band.at(0, 7));
}

void test_frame_is_placed_by_its_feet() {
  Band band(32);
  engine::Canvas c(band.sprite, 0);
  engine::draw_frame(c, kImage, 0, 0, 20, 10);  // piedi (1, 4) del fotogramma in (20, 10)
  TEST_ASSERT_EQUAL_HEX16(0x1111, band.at(19, 6));
  TEST_ASSERT_EQUAL_HEX16(0x4444, band.at(20, 9));
  TEST_ASSERT_EQUAL_HEX16(0, band.at(20, 10));
}

void test_off_band_and_off_screen_are_ignored() {
  Band band(32);
  engine::Canvas c(band.sprite, 64);
  engine::draw_image(c, kImage, 10, 0);
  engine::draw_image(c, kImage, -5, 70);
  engine::draw_image(c, kImage, engine::Canvas::kWidth - 1, 70);
  TEST_ASSERT_EQUAL_HEX16(0x2222, band.at(engine::Canvas::kWidth - 1, 7));
  TEST_ASSERT_EQUAL_HEX16(0, band.at(0, 0));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_image_split_across_two_bands);
  RUN_TEST(test_scaled_and_flipped);
  RUN_TEST(test_frame_is_placed_by_its_feet);
  RUN_TEST(test_off_band_and_off_screen_are_ignored);
  return UNITY_END();
}
