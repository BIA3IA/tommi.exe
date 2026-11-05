#pragma once

#include <cstdint>

namespace platform::fake {

void set_buttons(uint8_t mask);
void set_millis(uint32_t ms);
void advance_millis(uint32_t ms);

}  // namespace platform::fake
