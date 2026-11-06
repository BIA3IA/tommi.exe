#include <unity.h>

#include <algorithm>
#include <vector>

#include "engine/image.h"
#include "generated/images_check.h"

namespace {

using engine::Canvas;
using Screen = std::vector<uint16_t>;
using gen::img::check::FrameCrc;

constexpr uint16_t kBlack = 0x0000;
constexpr uint16_t kWhite = 0xFFFF;

// Disegna un fotogramma a fasce di 32 righe come fa il gioco, su uno sfondo uniforme.
Screen render(const FrameCrc& f, int left, int top, bool flip, uint16_t background) {
  const auto& sheet = *f.sheet;
  Screen screen(Canvas::kWidth * Canvas::kHeight, background);
  LGFX_Sprite band;
  band.setColorDepth(16);
  band.createSprite(Canvas::kWidth, 32);
  const int ax = flip ? sheet.frame_w - 1 - sheet.anchor_x : sheet.anchor_x;
  for (int band_top = 0; band_top < Canvas::kHeight; band_top += 32) {
    Canvas canvas(band, band_top);
    if (!canvas.touches(top, sheet.frame_h)) continue;
    std::fill(canvas.row(band_top), canvas.row(band_top) + Canvas::kWidth * 32, background);
    engine::draw_frame(canvas, sheet, f.column, f.row, left + ax, top + sheet.anchor_y, flip);
    std::copy(canvas.row(band_top), canvas.row(band_top) + Canvas::kWidth * 32,
              screen.begin() + band_top * Canvas::kWidth);
  }
  return screen;
}

uint32_t crc32(uint32_t crc, uint8_t byte) {
  crc = ~crc ^ byte;
  for (int i = 0; i < 8; ++i) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1)));
  return ~crc;
}

// Stessa codifica di frame_crc in tools/images.py.
uint32_t frame_crc(const FrameCrc& f, bool flip) {
  constexpr int left = 100, top = 37;
  const Screen on_black = render(f, left, top, flip, kBlack);
  const Screen on_white = render(f, left, top, flip, kWhite);
  uint32_t crc = 0;
  for (int y = top; y < top + f.sheet->frame_h; ++y) {
    for (int x = left; x < left + f.sheet->frame_w; ++x) {
      const uint16_t a = on_black[y * Canvas::kWidth + x];
      const uint16_t b = on_white[y * Canvas::kWidth + x];
      if (a == kBlack && b == kWhite) {
        crc = crc32(crc, 0);
        continue;
      }
      TEST_ASSERT_EQUAL_HEX16(a, b);
      crc = crc32(crc32(crc32(crc, 1), a & 0xFF), a >> 8);
    }
  }
  return crc;
}

}  // namespace

void setUp() {}
void tearDown() {}

void test_every_sprite_frame_matches_the_png() {
  TEST_ASSERT_GREATER_THAN(0, gen::img::check::kFrameCount);
  for (size_t i = 0; i < gen::img::check::kFrameCount; ++i) {
    const FrameCrc& f = gen::img::check::kFrames[i];
    TEST_ASSERT_NOT_NULL(f.sheet->frames);
    TEST_ASSERT_EQUAL_HEX32(f.crc, frame_crc(f, false));
    TEST_ASSERT_EQUAL_HEX32(f.crc_flipped, frame_crc(f, true));
  }
}

// Ai bordi dello schermo si vede esattamente la parte corrispondente del fotogramma intero.
void test_frames_clipped_at_screen_edges_match_the_whole_frame() {
  for (size_t i = 0; i < gen::img::check::kFrameCount; ++i) {
    const FrameCrc& f = gen::img::check::kFrames[i];
    const int fw = f.sheet->frame_w, fh = f.sheet->frame_h;
    for (bool flip : {false, true}) {
      constexpr int ref_left = 100, ref_top = 100;
      const Screen whole = render(f, ref_left, ref_top, flip, kBlack);
      const int corners[][2] = {{-fw / 2, -fh / 2}, {Canvas::kWidth - fw / 2, Canvas::kHeight - fh / 2}};
      for (const auto& corner : corners) {
        const Screen clipped = render(f, corner[0], corner[1], flip, kBlack);
        for (int fy = 0; fy < fh; ++fy) {
          for (int fx = 0; fx < fw; ++fx) {
            const int x = corner[0] + fx, y = corner[1] + fy;
            if (x < 0 || x >= Canvas::kWidth || y < 0 || y >= Canvas::kHeight) continue;
            TEST_ASSERT_EQUAL_HEX16(whole[(ref_top + fy) * Canvas::kWidth + ref_left + fx],
                                    clipped[y * Canvas::kWidth + x]);
          }
        }
      }
    }
  }
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_every_sprite_frame_matches_the_png);
  RUN_TEST(test_frames_clipped_at_screen_edges_match_the_whole_frame);
  return UNITY_END();
}
