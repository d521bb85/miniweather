#include <cassert>
#include <cstdio>
#include <cstring>
#include <Arduino.h>
#include <SensirionI2cScd4x.h>
#include "weather.h"
#include "dashboard.h"

int main() {
    weather::Station s;
    using Sensor = SensirionI2cScd4x;
    auto *reg = Wire.registers;
    reg[0xd0] = 0x58;
    reg[0xf3] = 1;
    const auto start = millis();
    weather::poll(s);
    assert(!s.bosch.valid && millis() - start == 5 && Sensor::starts == 0);
    reg[0xf3] = 0;
    const uint8_t tp[] = {112,107,67,103,24,252,125,142,67,214,208,11,
                          39,11,140,0,249,255,140,60,248,198,112,23};
    const uint8_t raw[] = {0x65,0x5a,0xc0,0x7e,0xed,0};
    std::memcpy(reg + 0x88, tp, sizeof(tp));
    std::memcpy(reg + 0xf7, raw, sizeof(raw));
    nowMs += 1000;  // Includes millis() rollover while the SCD41 settles.
    weather::poll(s);
    assert(Sensor::starts == 1 && !s.bosch.valid && reg[0xf4] == 0x4f);
    Sensor::ready = true;
    nowMs += 5000;
    weather::poll(s);
    assert(s.bosch.valid && s.scd.valid && s.ppm == 650);
    assert(s.chip == 0x58 && dashboard::Values::from(s).field[dashboard::humidity] == 45);
    Sensor::ready = false;
    Wire.shortRead = true;
    nowMs += 1000;
    weather::poll(s);
    assert(!s.bosch.valid && s.scd.valid);
    assert(dashboard::Values::from(s).field[dashboard::humidity] == 45);
    Wire.shortRead = false;
    nowMs += 1000;
    weather::poll(s);
    nowMs += 10000;
    weather::poll(s);
    assert(s.bosch.valid && !s.scd.valid);
    assert(isnan(dashboard::Values::from(s).field[dashboard::humidity]));
    nowMs += 1000;
    weather::poll(s);
    nowMs += 1000;
    weather::poll(s);
    assert(Sensor::starts == 2);
    std::puts("Polling OK: stuck status, short read, stale data, retry, rollover");
}
