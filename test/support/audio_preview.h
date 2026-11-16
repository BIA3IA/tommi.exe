#pragma once

#include <unity.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "engine/synth.h"

namespace audio_preview {

// Stessi blocchi del task ESP32; nessuna ricostruzione della sintesi nei test.
inline void append(engine::Synth& synth, std::vector<uint8_t>& audio, std::size_t count) {
  const std::size_t start = audio.size();
  audio.resize(start + count);
  for (std::size_t offset = start; offset < audio.size(); offset += 128) {
    synth.fill(audio.data() + offset, std::min<std::size_t>(128, audio.size() - offset));
  }
}

inline void write(const char* directory, const std::string& name, const std::vector<uint8_t>& audio) {
  const uint32_t size = static_cast<uint32_t>(audio.size());
  const auto le = [](uint32_t value, int bytes) {
    std::string result;
    for (int i = 0; i < bytes; ++i) result += static_cast<char>(value >> (8 * i));
    return result;
  };
  const std::string header = "RIFF" + le(size + 36 + (size & 1), 4) + "WAVEfmt " + le(16, 4) +
      le(1, 2) + le(1, 2) + le(engine::Synth::kSampleRate, 4) +
      le(engine::Synth::kSampleRate, 4) + le(1, 2) + le(8, 2) + "data" + le(size, 4);
  const std::string path = std::string(directory) + "/" + name + ".wav";
  FILE* file = std::fopen(path.c_str(), "wb");
  TEST_ASSERT_NOT_NULL_MESSAGE(file, path.c_str());
  const bool written = std::fwrite(header.data(), 1, header.size(), file) == header.size() &&
      std::fwrite(audio.data(), 1, audio.size(), file) == audio.size() &&
      (!(size & 1) || std::fputc(0, file) != EOF);
  const int closed = std::fclose(file);
  TEST_ASSERT_TRUE_MESSAGE(written && closed == 0, path.c_str());
}

}  // namespace audio_preview
