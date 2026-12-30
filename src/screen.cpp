#include "screen.h"

#include <stdio.h>

namespace screen {
namespace {
using namespace dashboard;

constexpr int split = 64;
constexpr int rowHeight = 16;
constexpr int listX = split + 7;  // 5 pixels for the arrow, then 2 for spacing.
constexpr int unitGap = 2;

struct Legend {
    const char *name;
    const char *unit;
    int8_t nameY, unitY, rowUnitY;  // Baselines include the descenders in "ppm".
    int8_t unitWidth;
};

constexpr Legend legends[count] = {
    {"CO2",      "ppm", 13, 59, 11, 26},
    {"pressure", "hPa", 10, 62, 13, 26},
    {"temp",     "°C",  12, 62, 14, 15},
    {"humidity", "%",   12, 62, 13,  8},
};

struct Typeface {
    const uint8_t *font;
    int8_t width, pointWidth, minusLift;
};

constexpr Typeface large = {u8g2_font_logisoso24_tn, 12, 3, 3};
constexpr Typeface small = {u8g2_font_7x14B_tr, 6, 2, 0};
static_assert(5 * large.width + 4 <= split, "Five-digit CO2 reading must fit");
static_assert(listX + 5 * small.width + 4 + unitGap + 20 <= 128, "Room for ppm");

// Give every digit a fixed cell, including narrow glyphs like '1'.
int number(u8g2_t *d, const char *text, const Typeface &face, int baseline, bool centered) {
    u8g2_SetFont(d, face.font);
    const auto cell = [&](char c) { return c == '.' ? face.pointWidth : face.width; };
    int width = -1;
    for (const char *c = text; *c; ++c) width += cell(*c) + 1;
    int x = centered ? (split + 1 - width) / 2 : listX;
    for (const char *c = text; *c; ++c) {
        const int bearing = u8g2_GetXOffsetGlyph(d, *c);
        const int inset = (cell(*c) + 1 - d->font_decode.glyph_width) / 2;
        const int y = baseline - (*c == '-' ? face.minusLift : 0);
        u8g2_DrawGlyph(d, x + inset - bearing, y, *c);
        x += cell(*c) + 1;
    }
    return width;
}

void indicator(u8g2_t *d, trend::Direction dir) {
    constexpr int x = 49, y = 55;
    if (dir == trend::Direction::unknown) {
        for (int dx = -5; dx <= 3; dx += 4) u8g2_DrawBox(d, x + dx, y - 1, 2, 2);
    } else if (dir == trend::Direction::steady) {
        u8g2_DrawBox(d, x - 5, y - 3, 11, 2);
        u8g2_DrawBox(d, x - 5, y + 2, 11, 2);
    } else {
        u8g2_DrawBox(d, x - 1, y - 4 - (dir == trend::Direction::falling), 3, 10);
        for (int i = 0; i <= 5; ++i) {
            u8g2_DrawHLine(d, x - i, y + (i - 5) * int(dir), 2 * i + 1);
        }
    }
}

void spotlight(u8g2_t *d, const Legend &item, const char *text, trend::Direction dir) {
    u8g2_SetFont(d, u8g2_font_7x14B_tr);
    const int w = u8g2_GetStrWidth(d, item.name);
    u8g2_DrawStr(d, (split + 1 - w) / 2, item.nameY, item.name);
    number(d, text, large, 44, true);
    u8g2_SetFont(d, u8g2_font_9x15B_tf);
    const int x = 6 + (31 - item.unitWidth) / 2 - u8g2_GetXOffsetUTF8(d, item.unit);
    u8g2_DrawUTF8(d, x, item.unitY, item.unit);
    indicator(d, dir);
}

void row(u8g2_t *d, const Legend &item, const char *text, int top, bool active) {
    if (active) {
        for (int x = 0; x < 5; ++x) {
            u8g2_DrawVLine(d, split + x, top + 4 + x, 9 - 2 * x);
        }
    }
    const int width = number(d, text, small, top + 13, false);
    u8g2_SetFont(d, u8g2_font_7x14_tf);
    const int x = listX + width + unitGap - u8g2_GetXOffsetUTF8(d, item.unit);
    u8g2_DrawUTF8(d, x, top + item.rowUnitY, item.unit);
}
}  // namespace

void draw(u8g2_t *d, const dashboard::History &history, dashboard::Metric selected) {
    u8g2_ClearBuffer(d);
    u8g2_SetDrawColor(d, 1);
    u8g2_SetFontMode(d, 1);
    for (int i = 0; i < count; ++i) {
        const float v = history.current().field[i];
        char text[12] = "--";
        if (isfinite(v)) {
            if (i == co2 || i == pressure) snprintf(text, sizeof(text), "%ld", lroundf(v));
            else snprintf(text, sizeof(text), "%.1f", fabsf(v) < .05f ? 0.f : v);
        }
        if (i == selected) spotlight(d, legends[i], text, history.direction(selected));
        row(d, legends[i], text, i * rowHeight, i == selected);
    }
}
}  // namespace screen
