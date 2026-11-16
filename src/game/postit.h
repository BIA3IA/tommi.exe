#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace game {

struct Postit {
  static constexpr int kSize = 96;
  static constexpr std::size_t kBytes = kSize * kSize / 8;
  std::array<uint8_t, kBytes> pixels{};

  bool ink(int x, int y) const;
  void dot(int x, int y, bool black);
  void line(int x0, int y0, int x1, int y1, bool black);
  bool empty() const;
};

class PostitAlbum {
 public:
  static constexpr int kSlots = 8;
  enum class Status { Empty, Saved, Damaged, Error };

  Status read(int slot, Postit& note) const;
  bool write(int slot, const Postit& note) const;
  bool erase(int slot) const;
};

}  // namespace game
