#pragma once
#include <stdint.h>

inline uint32_t nowMs = UINT32_MAX - 400;
inline uint32_t millis() { return nowMs; }
inline void delay(uint32_t ms) { nowMs += ms; }
