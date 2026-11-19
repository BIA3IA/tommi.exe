#include "postit.h"

#include <algorithm>
#include <cstdlib>

#include "../platform/platform.h"

namespace game {
namespace {
constexpr std::size_t kPayload = 4 + Postit::kBytes;
using Record = std::array<uint8_t, kPayload + 4>;

uint32_t checksum(const Record& data) {
  uint32_t hash = 2166136261u;
  for (std::size_t i = 0; i < kPayload; ++i) hash = (hash ^ data[i]) * 16777619u;
  return hash;
}

bool store(int slot, const Postit& note, bool present) {
  if (slot < 0 || slot >= PostitAlbum::kSlots) return false;
  Record data{};
  data[0] = 'P';
  data[1] = 'I';
  data[2] = 1;
  data[3] = present;
  std::copy(note.pixels.begin(), note.pixels.end(), data.begin() + 4);
  const uint32_t hash = checksum(data);
  for (int i = 0; i < 4; ++i) data[kPayload + i] = hash >> (8 * i);
  return platform::postit_write(slot, data.data(), data.size());
}
}  // namespace

bool Postit::ink(int x, int y) const {
  if (x < 0 || x >= kSize || y < 0 || y >= kSize) return false;
  const int bit = y * kSize + x;
  return pixels[bit / 8] & (1u << (bit % 8));
}

void Postit::dot(int x, int y, bool black) {
  if (x < 0 || x >= kSize || y < 0 || y >= kSize) return;
  const int bit = y * kSize + x;
  const uint8_t mask = 1u << (bit % 8);
  if (black) pixels[bit / 8] |= mask;
  else pixels[bit / 8] &= ~mask;
}

void Postit::line(int x0, int y0, int x1, int y1, bool black) {
  x0 = std::clamp(x0, 0, kSize - 1);
  y0 = std::clamp(y0, 0, kSize - 1);
  x1 = std::clamp(x1, 0, kSize - 1);
  y1 = std::clamp(y1, 0, kSize - 1);
  const int dx = std::abs(x1 - x0), dy = -std::abs(y1 - y0);
  const int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
  int error = dx + dy;
  while (true) {
    const int radius = black ? 1 : 2;  // penna di tre pixel, gomma più larga
    for (int y = y0 - radius; y <= y0 + radius; ++y)
      for (int x = x0 - radius; x <= x0 + radius; ++x) dot(x, y, black);
    if (x0 == x1 && y0 == y1) break;
    const int twice = 2 * error;
    if (twice >= dy) {
      error += dy;
      x0 += sx;
    }
    if (twice <= dx) {
      error += dx;
      y0 += sy;
    }
  }
}

bool Postit::empty() const {
  return std::all_of(pixels.begin(), pixels.end(), [](uint8_t byte) { return byte == 0; });
}

PostitAlbum::Status PostitAlbum::read(int slot, Postit& note) const {
  if (slot < 0 || slot >= kSlots) return Status::Error;
  Record data{};
  std::size_t size = 0;
  if (!platform::postit_read(slot, data.data(), data.size(), size)) return Status::Error;
  if (size == 0) return Status::Empty;
  if (size != data.size() || data[0] != 'P' || data[1] != 'I' || data[2] != 1 || data[3] > 1)
    return Status::Damaged;
  uint32_t stored = 0;
  for (int i = 0; i < 4; ++i) stored |= static_cast<uint32_t>(data[kPayload + i]) << (8 * i);
  if (stored != checksum(data)) return Status::Damaged;
  if (!data[3]) return Status::Empty;
  std::copy(data.begin() + 4, data.begin() + kPayload, note.pixels.begin());
  return Status::Saved;
}

bool PostitAlbum::write(int slot, const Postit& note) const { return !note.empty() && store(slot, note, true); }
bool PostitAlbum::erase(int slot) const { return store(slot, Postit{}, false); }

}  // namespace game
