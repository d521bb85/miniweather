#include <Arduino.h>
#include <initializer_list>
#include <Wire.h>
#include <SensirionI2cScd4x.h>

#include "bosch.h"
#include "weather.h"

namespace weather {
namespace {
SensirionI2cScd4x scd;
enum class Phase { probe, settling, measuring };
Phase scdPhase = Phase::probe;
uint32_t lastReady = 0;
bosch::Calibration calibration{};
bool configured = false;

bool writePair(uint8_t addr, uint8_t a, uint8_t b) {
    Wire.beginTransmission(addr);
    const bool queued = Wire.write(a) == 1 && Wire.write(b) == 1;
    return Wire.endTransmission() == 0 && queued;
}

bool readRegisters(uint8_t addr, uint8_t reg, uint8_t *dest, size_t length) {
    Wire.beginTransmission(addr);
    if (Wire.write(reg) != 1) {
        Wire.endTransmission();
        return false;
    }
    if (Wire.endTransmission(false) || Wire.requestFrom(addr, length) != length) return false;
    for (size_t i = 0; i < length; ++i) {
        const int value = Wire.read();
        if (value < 0) return false;
        dest[i] = uint8_t(value);
    }
    return true;
}

constexpr uint8_t measurement = (2 << 5) | (3 << 2) | 3;  // T x2, P x4, normal mode

bool configure(uint8_t addr, uint8_t id) {
    if (!writePair(addr, 0xe0, 0xb6)) return false;
    delay(5);
    // Never spin on status. A busy or disconnected sensor can retry next poll.
    uint8_t status;
    if (!readRegisters(addr, 0xf3, &status, 1) || (status & 1)) return false;
    uint8_t tp[24], h[7]{}, h1 = 0;
    if (!readRegisters(addr, 0x88, tp, sizeof(tp))) return false;
    if (id == bosch::bme) {
        if (!readRegisters(addr, 0xa1, &h1, 1) || !readRegisters(addr, 0xe1, h, sizeof(h))
            || !writePair(addr, 0xf2, 1)) return false;
    }
    return calibration.load(tp, h1, h) && (id == bosch::bmp || calibration.h2 != 0)
        && writePair(addr, 0xf5, 4 << 5)  // 500 ms standby, filter off
        && writePair(addr, 0xf4, measurement);
}

void pollBosch(Station &s) {
    s.bosch.valid = false;
    uint8_t id;
    if (!configured) {
        s.chip = s.address = 0;
        for (uint8_t addr : {0x76, 0x77}) {
            if (!readRegisters(addr, 0xd0, &id, 1)) continue;
            if ((id == bosch::bme || id == bosch::bmp) && configure(addr, id)) {
                s.chip = id;
                s.address = addr;
                configured = true;
                break;  // Allow the first conversion to complete before next poll.
            }
        }
        return;
    }

    uint8_t mode, frame[8]{};
    bosch::Reading sample;
    configured = readRegisters(s.address, 0xd0, &id, 1) && id == s.chip
        && readRegisters(s.address, 0xf4, &mode, 1) && mode == measurement
        && readRegisters(s.address, 0xf7, frame, s.hasHumidity() ? 8 : 6)
        && calibration.decode(frame, s.hasHumidity(), sample)
        && s.acceptBosch(sample.celsius, sample.hPa, sample.rh);
}

bool startScd(Station &s) {
    uint16_t word;
    if (!scd.getSensorVariantRaw(word)) {
        s.variant = word;
    } else {
        uint64_t serialNumber;
        if (scd.getSerialNumber(serialNumber)) return false;
    }
    if (scd.startPeriodicMeasurement()) return false;
    lastReady = millis();
    return true;
}

void pollScd(Station &s) {
    if (scdPhase == Phase::probe) {
        s.scd.valid = false;
        s.variant = unknownVariant;
        scd.begin(Wire, scdAddress);
        // Stop periodic mode after an MCU-only reset. The library's stop
        // blocks for 500 ms, so send the same command and yield to the UI.
        Wire.beginTransmission(scdAddress);
        if (Wire.endTransmission() == 0) {
            // An already idle sensor may reject stop. Verify identity next.
            writePair(scdAddress, 0x3f, 0x86);
            lastReady = millis();
            scdPhase = Phase::settling;
        }
        return;
    }
    if (scdPhase == Phase::settling) {
        if (millis() - lastReady >= 500)
            scdPhase = startScd(s) ? Phase::measuring : Phase::probe;
        return;
    }
    bool ready = false;
    int16_t error = scd.getDataReadyStatus(ready);
    if (!error && ready) {
        uint16_t ppm;
        float temp, humidity;
        error = scd.readMeasurement(ppm, temp, humidity);
        if (!error && s.acceptScd(ppm, temp, humidity)) {
            lastReady = millis();
            return;
        }
        s.scd.valid = false;
    }
    if (error) s.scd.valid = false;
    if (millis() - lastReady >= 12000) {
        s.scd.valid = false;
        scdPhase = Phase::probe;
    }
}
}  // namespace

void poll(Station &s) {
    pollBosch(s);
    pollScd(s);
}
}  // namespace weather
