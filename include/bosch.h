#pragma once

#include <math.h>
#include <stdint.h>

// Bosch BME280 datasheet, §§4.2 and 8.1. The BMP280 shares the T/P registers.
// Keep wire format and compensation independent of Arduino and the I2C driver.
namespace bosch {
constexpr uint8_t bme = 0x60;
constexpr uint8_t bmp = 0x58;

struct Reading {
    float celsius, hPa, rh;
};

struct Calibration {
    uint16_t t1, p1;
    int16_t t2, t3, p2, p3, p4, p5, p6, p7, p8, p9;
    uint8_t h1, h3;
    int16_t h2, h4, h5;
    int8_t h6;

    static uint16_t word(const uint8_t *p) {
        return uint16_t(p[0]) | (uint16_t(p[1]) << 8);
    }

    static int16_t signed12(uint16_t raw) {
        return raw & 0x800 ? int(raw) - 4096 : raw;
    }

    // Registers 0x88..0x9f, plus 0xa1 and 0xe1..0xe7 on BME280.
    bool load(const uint8_t (&tp)[24], uint8_t hum1, const uint8_t (&h)[7]) {
        t1 = word(tp);
        t2 = int16_t(word(tp + 2));
        t3 = int16_t(word(tp + 4));
        p1 = word(tp + 6);
        p2 = int16_t(word(tp + 8));
        p3 = int16_t(word(tp + 10));
        p4 = int16_t(word(tp + 12));
        p5 = int16_t(word(tp + 14));
        p6 = int16_t(word(tp + 16));
        p7 = int16_t(word(tp + 18));
        p8 = int16_t(word(tp + 20));
        p9 = int16_t(word(tp + 22));
        h1 = hum1;
        h2 = int16_t(word(h));
        h3 = h[2];
        h4 = signed12((h[3] << 4) | (h[4] & 15));
        h5 = signed12((h[5] << 4) | (h[4] >> 4));
        h6 = int8_t(h[6]);
        return t1 && t1 != 0xffff && p1 && p1 != 0xffff;
    }

    static uint32_t adc20(const uint8_t *b) {
        return (uint32_t(b[0]) << 12) | (uint32_t(b[1]) << 4) | (b[2] >> 4);
    }

    bool decode(const uint8_t (&frame)[8], bool humidity, Reading &out) const {
        const auto rawP = adc20(frame);
        const auto rawT = adc20(frame + 3);
        const auto rawH = (frame[6] << 8) | frame[7];
        if (rawT == 0x80000 || rawP == 0x80000 || (humidity && rawH == 0x8000)) return false;

        // All three quantities must use the temperature from this same burst.
        const double t = rawT / 16384.0 - t1 / 1024.0;
        const double fine = t * (t2 + t * t3 / 64.0);
        const double v = fine * .5 - 64000;
        const double offset = p4 * 65536.0 + v * (p5 * .5 + v * p6 / 131072.0);
        const double gain = p1 * (1 + v * (p2 + v * p3 / 524288.0) / 17179869184.0);
        if (gain <= 0) return false;
        const double pa = (1048576 - rawP - offset / 4096.0) * 6250.0 / gain;
        const double correction = p7 + pa * (p8 / 32768.0 + pa * p9 / 2147483648.0);
        out = {float(fine / 5120.0), float((pa + correction / 16.0) / 100.0), NAN};
        if (humidity) {
            const double d = fine - 76800;
            const double zero = h4 * 64.0 + h5 * d / 16384.0;
            const double scale = 1 + h6 * d / 67108864.0 * (1 + h3 * d / 67108864.0);
            const double rh = (rawH - zero) * h2 / 65536.0 * scale;
            out.rh = float(fmin(100.0, fmax(0.0, rh * (1 - h1 * rh / 524288.0))));
        }
        return true;
    }
};
}  // namespace bosch
