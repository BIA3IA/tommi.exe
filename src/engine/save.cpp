#include "save.h"

#include <cstdint>
#include <cstring>

#include "../platform/platform.h"

namespace engine {

namespace {

constexpr uint8_t kMagic[4] = {'T', 'M', 'S', '1'};
constexpr size_t kCapacity = 3072;
constexpr size_t kCrcSize = 4;

// Salvataggio e caricamento non sono mai contemporanei: basta un buffer solo.
uint8_t buffer[kCapacity + kCrcSize];

uint32_t crc32(const uint8_t* data, size_t size) {
  uint32_t crc = 0xFFFFFFFFu;
  for (size_t i = 0; i < size; ++i) {
    crc ^= data[i];
    for (int bit = 0; bit < 8; ++bit) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
  }
  return ~crc;
}

class Writer {
 public:
  explicit Writer(uint8_t* out) : out_(out) {}
  void byte(uint8_t v) {
    if (size_ < kCapacity) out_[size_] = v;
    ++size_;
  }
  void text(const char* s) {
    const size_t n = std::strlen(s);
    byte(static_cast<uint8_t>(n));
    for (size_t i = 0; i < n; ++i) byte(static_cast<uint8_t>(s[i]));
  }
  bool overflowed() const { return size_ > kCapacity; }
  size_t size() const { return size_; }

 private:
  uint8_t* out_;
  size_t size_ = 0;
};

class Reader {
 public:
  Reader(const uint8_t* in, size_t size) : in_(in), size_(size) {}
  bool byte(uint8_t& v) {
    if (pos_ >= size_) return false;
    v = in_[pos_++];
    return true;
  }
  // Copia in out (troncando se serve) e restituisce false se i dati finiscono prima.
  bool text(char* out, size_t capacity) {
    uint8_t n;
    if (!byte(n) || pos_ + n > size_) return false;
    const size_t copied = n < capacity ? n : capacity - 1;
    std::memcpy(out, in_ + pos_, copied);
    out[copied] = '\0';
    pos_ += n;
    return true;
  }

 private:
  const uint8_t* in_;
  size_t size_;
  size_t pos_ = 0;
};

const gen::story::StateName* find(const gen::story::StateName* names, size_t count, const char* name) {
  for (size_t i = 0; i < count; ++i) {
    if (std::strcmp(names[i].name, name) == 0) return &names[i];
  }
  return nullptr;
}

}  // namespace

bool save_game(const GameState& state, const SavePoint& where) {
  Writer w(buffer);
  for (uint8_t b : kMagic) w.byte(b);
  w.text(where.room);
  w.text(where.spawn);
  w.text(state.cat_name);

  uint8_t set_flags = 0;
  for (size_t i = 0; i < gen::story::kFlagCount; ++i) set_flags += state.flags[gen::story::kFlagNames[i].id];
  w.byte(set_flags);
  for (size_t i = 0; i < gen::story::kFlagCount; ++i) {
    if (state.flags[gen::story::kFlagNames[i].id]) w.text(gen::story::kFlagNames[i].name);
  }

  uint8_t nonzero = 0;
  for (size_t i = 0; i < gen::story::kCounterCount; ++i) nonzero += state.counters[gen::story::kCounterNames[i].id] != 0;
  w.byte(nonzero);
  for (size_t i = 0; i < gen::story::kCounterCount; ++i) {
    const uint8_t value = state.counters[gen::story::kCounterNames[i].id];
    if (value == 0) continue;
    w.text(gen::story::kCounterNames[i].name);
    w.byte(value);
  }

  if (w.overflowed()) return false;
  const size_t size = w.size();
  const uint32_t crc = crc32(buffer, size);
  for (size_t i = 0; i < kCrcSize; ++i) buffer[size + i] = static_cast<uint8_t>(crc >> (8 * i));
  return platform::save_write(buffer, size + kCrcSize);
}

bool load_game(GameState& state, SavePoint& where) {
  size_t size = 0;
  if (!platform::save_read(buffer, sizeof(buffer), size) || size < sizeof(kMagic) + kCrcSize) return false;
  if (std::memcmp(buffer, kMagic, sizeof(kMagic)) != 0) return false;
  uint32_t stored = 0;
  for (size_t i = 0; i < kCrcSize; ++i) stored |= static_cast<uint32_t>(buffer[size - kCrcSize + i]) << (8 * i);
  if (crc32(buffer, size - kCrcSize) != stored) return false;

  // Si legge in una copia: un salvataggio troncato non deve lasciare uno stato a metà.
  GameState loaded;
  SavePoint point;
  Reader r(buffer + sizeof(kMagic), size - sizeof(kMagic) - kCrcSize);
  char name[64];
  uint8_t count;
  if (!r.text(point.room, sizeof(point.room)) || !r.text(point.spawn, sizeof(point.spawn)) ||
      !r.text(loaded.cat_name, sizeof(loaded.cat_name)) || !r.byte(count)) {
    return false;
  }
  for (uint8_t i = 0; i < count; ++i) {
    if (!r.text(name, sizeof(name))) return false;
    if (const auto* f = find(gen::story::kFlagNames, gen::story::kFlagCount, name)) loaded.flags[f->id] = true;
  }
  if (!r.byte(count)) return false;
  for (uint8_t i = 0; i < count; ++i) {
    uint8_t value;
    if (!r.text(name, sizeof(name)) || !r.byte(value)) return false;
    if (const auto* c = find(gen::story::kCounterNames, gen::story::kCounterCount, name)) loaded.counters[c->id] = value;
  }

  state = loaded;
  where = point;
  return true;
}

}  // namespace engine
