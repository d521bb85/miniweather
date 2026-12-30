#pragma once
#include "Wire.h"

struct SensirionI2cScd4x {
    static inline bool ready = false;
    static inline int starts = 0;
    void begin(FakeWire &, uint8_t) {}
    int getSensorVariantRaw(uint16_t &v) { v = 0x1441; return 0; }
    int getSerialNumber(uint64_t &) { return -1; }
    int startPeriodicMeasurement() { ++starts; return 0; }
    int getDataReadyStatus(bool &result) { result = ready; return 0; }
    int readMeasurement(uint16_t &co2, float &t, float &h) {
        co2 = 650; t = 22; h = 45; return 0;
    }
};
