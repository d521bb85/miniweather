#pragma once

#include <stdint.h>

namespace config {
constexpr uint8_t sda = 10;
constexpr uint8_t scl = 11;
constexpr uint8_t rotation = 4;  // ADC1_CH3. Analog signal, 0 to 3.3 V.
constexpr uint8_t button = 12;  // Normally open contact to GND.
constexpr uint32_t i2cHz = 100000;
constexpr uint32_t debounceMs = 30;
static_assert(rotation != sda && rotation != scl && rotation != button);
static_assert(sda != scl && sda != button && scl != button);
}  // namespace config
