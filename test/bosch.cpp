#include <cassert>
#include <cmath>
#include <cstdio>
#include "bosch.h"

int main() {
    using namespace bosch;
    // Bosch BMP280 reference example, with synthetic humidity calibration.
    uint8_t tp[24] = {0x70, 0x6b, 0x43, 0x67, 0x18, 0xfc, 0x7d, 0x8e,
                      0x43, 0xd6, 0xd0, 0x0b, 0x27, 0x0b, 0x8c, 0x00,
                      0xf9, 0xff, 0x8c, 0x3c, 0xf8, 0xc6, 0x70, 0x17};
    uint8_t h[7] = {0x6a, 1, 0, 0x13, 0x2b, 3, 30};
    uint8_t frame[8] = {0x65, 0x5a, 0xc0, 0x7e, 0xed, 0, 0x75, 0x30};
    Calibration cal{};
    Reading out{};
    assert(cal.load(tp, 75, h));
    assert(cal.h4 == 315 && cal.h5 == 50 && cal.t3 == -1000);
    assert(cal.decode(frame, true, out));
    assert(std::fabs(out.celsius - 25.08) < .01);
    assert(std::fabs(out.hPa - 1006.53) < .01);
    assert(std::fabs(out.rh - 54.29) < .01);
    assert(cal.decode(frame, false, out) && std::isnan(out.rh));
    frame[6] = 0x80;
    frame[7] = 0;
    assert(!cal.decode(frame, true, out));
    assert(cal.decode(frame, false, out));
    frame[0] = 0x80;
    frame[1] = frame[2] = 0;
    assert(!cal.decode(frame, false, out));
    h[3] = 0xff;
    h[5] = 0x80;
    h[6] = 0x80;
    assert(cal.load(tp, 75, h));
    assert(cal.h4 == -5 && cal.h5 == -2046 && cal.h6 == -128);
    tp[6] = tp[7] = 0;
    assert(!cal.load(tp, 75, h));
    std::puts("Bosch OK: calibration, burst, skipped conversions, BMP fallback");
}
