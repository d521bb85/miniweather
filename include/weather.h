#pragma once

#include <stdint.h>

namespace weather {
constexpr uint8_t scdAddress = 0x62;
constexpr uint16_t unknownVariant = 0xffff;

constexpr const char *scdName(uint16_t variant) {
    // Only the high nibble of the 0x202F response identifies the product.
    switch (variant >> 12) {
        case 0: return "SCD40";
        case 1: return "SCD41";
        case 2: return "SCD42";
        case 5: return "SCD43";
        default: return "SCD4x";
    }
}

constexpr const char *boschName(uint8_t chip) {
    return chip == 0x60 ? "BME280" : chip == 0x58 ? "BMP280" : "B?280";
}

struct Climate {
    float celsius = 0;
    float rh = 0;
    bool valid = false;
    uint32_t samples = 0;

    void update(float t, float h) {
        celsius = t;
        rh = h;
        valid = true;
        ++samples;
    }
};

struct Station {
    uint16_t variant = unknownVariant;
    uint16_t ppm = 0;
    Climate scd;
    uint8_t address = 0;
    uint8_t chip = 0;
    float hPa = 0;
    Climate bosch;

    bool hasHumidity() const { return chip == 0x60; }

    bool acceptBosch(float t, float p, float h) {
        bosch.valid = (chip == 0x58 || hasHumidity()) && t >= -40 && t <= 85 &&
                      p >= 300 && p <= 1100 && (!hasHumidity() || (h >= 0 && h <= 100));
        if (!bosch.valid) return false;
        hPa = p;
        bosch.update(t, h);
        return true;
    }

    bool acceptScd(uint16_t co2, float t, float h) {
        scd.valid = co2 > 0 && co2 <= 40000 && t >= -45 && t <= 130 && h >= 0 && h <= 100;
        if (!scd.valid) return false;
        ppm = co2;
        scd.update(t, h);
        return true;
    }
};

void poll(Station &station);
}  // namespace weather
