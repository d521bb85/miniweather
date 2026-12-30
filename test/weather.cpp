#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include "weather.h"

int main() {
    using namespace weather;
    assert(!strcmp(scdName(0x0440), "SCD40"));
    assert(!strcmp(scdName(0x1441), "SCD41"));
    assert(!strcmp(scdName(0x1abc), "SCD41"));
    assert(!strcmp(scdName(0x5441), "SCD43"));
    assert(!strcmp(scdName(unknownVariant), "SCD4x"));
    Station s;
    assert(!s.bosch.valid && !s.scd.valid);
    assert(!s.acceptBosch(24, 1000, 50));
    s.chip = 0x58;
    assert(!s.hasHumidity() && !strcmp(boschName(s.chip), "BMP280"));
    assert(s.acceptBosch(24, 994.7f, NAN));
    s.chip = 0x60;
    assert(s.hasHumidity() && !strcmp(boschName(s.chip), "BME280"));
    assert(!s.acceptBosch(21, 994.7f, NAN) && !s.bosch.valid);
    assert(!s.acceptBosch(21, 99470, 49));
    assert(s.acceptBosch(-2, 1013.2f, 100));
    assert(s.bosch.samples == 2 && s.bosch.rh == 100);
    assert(s.acceptScd(534, 22.1f, 48.7f));
    assert(!s.acceptScd(0, 22, 50) && !s.scd.valid);
    assert(!s.acceptScd(500, NAN, 50));
    assert(!s.acceptScd(500, 22, 101));
    assert(s.acceptScd(1200, 24.5f, 52.1f));
    assert(s.scd.samples == 2 && s.ppm == 1200 && s.bosch.celsius == -2);
    std::puts("Weather OK: part IDs, independent samples, missing humidity, invalid frames");
}
