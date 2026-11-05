#pragma once

#include <cstddef>
#include <cstdint>

namespace platform::fake {

void pull_audio(uint8_t* samples, size_t count);
uint32_t audio_sample_rate();

void set_buttons(uint8_t mask);
void set_millis(uint32_t ms);
void advance_millis(uint32_t ms);

}  // namespace platform::fake
