#pragma once

#include <clib/u8g2.h>
#include "dashboard.h"

namespace screen {
void draw(u8g2_t *d, const dashboard::History &history, dashboard::Metric selected);
}  // namespace screen
