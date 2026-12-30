#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>

#include "config.h"
#include "dashboard.h"
#include "rotation.h"
#include "screen.h"
#include "weather.h"

namespace {
U8G2_SSD1306_128X64_NONAME_F_HW_I2C oled(
    U8G2_R0, U8X8_PIN_NONE, config::scl, config::sda);
uint8_t address = 0;
bool wireReady = false;
weather::Station station;
dashboard::Selector selector;
dashboard::History history;
dashboard::Metric selected = dashboard::co2;
uint32_t lastPoll = 0;
uint32_t lastCommand = 0;

bool responds(uint8_t addr) {
    Wire.beginTransmission(addr);
    return Wire.endTransmission() == 0;
}

void checkScreen() {
    if (!wireReady) {
        wireReady = Wire.begin(config::sda, config::scl, config::i2cHz);
        if (!wireReady) return;
        Wire.setTimeOut(25);
    }
    if (address && responds(address)) return;
    address = responds(0x3C) ? 0x3C : (responds(0x3D) ? 0x3D : 0);
    if (!address) return;
    oled.setI2CAddress(address << 1);  // U8g2 expects the 8-bit bus address.
    oled.setBusClock(config::i2cHz);
    oled.begin();
    oled.setContrast(160);
}

// Scan on demand. Report the two IDs captured during sensor initialization.
void checkWiring() {
    if (!address) {
        // Sample idle levels with weak pulls only. Never drive a line high.
        if (wireReady && !Wire.end()) {
            Serial.println("I2C: could not release pins");
            return;
        }
        wireReady = false;
        pinMode(config::scl, INPUT_PULLDOWN);
        pinMode(config::sda, INPUT_PULLDOWN);
        delay(3);
        const int downSda = digitalRead(config::sda);
        const int downScl = digitalRead(config::scl);
        pinMode(config::sda, INPUT_PULLUP);
        pinMode(config::scl, INPUT_PULLUP);
        delay(3);
        Serial.printf("I2C: weak down SDA=%d SCL=%d, weak up SDA=%d SCL=%d\n",
                      downSda, downScl, digitalRead(config::sda), digitalRead(config::scl));
    }
    checkScreen();
    if (!wireReady) {
        Serial.println("I2C: Wire.begin failed");
        return;
    }
    unsigned count = 0;
    for (uint8_t addr = 0x08; addr < 0x78; ++addr) {
        Wire.beginTransmission(addr);
        const uint8_t status = Wire.endTransmission();
        if (status == 0) {
            Serial.printf("I2C: ACK 0x%02X\n", unsigned(addr));
            ++count;
        } else if (status != 2) {
            Serial.printf("I2C: error %u probing 0x%02X\n", unsigned(status), unsigned(addr));
            return;
        }
    }
    Serial.printf("I2C: %u responding addresses; OLED=0x%02X\n", count, unsigned(address));
    Serial.printf("ID 0x62 variant=0x%04X %s | 0x%02X chip=0x%02X %s\n",
                  unsigned(station.variant), weather::scdName(station.variant),
                  unsigned(station.address), unsigned(station.chip), weather::boschName(station.chip));
}

rotation::Reading sample(bool diagnostics) {
    rotation::Samples samples;
    for (int i = 0; i < 8; ++i) {
        // The raw and calibrated APIs make separate, consecutive conversions.
        const auto raw = diagnostics ? analogRead(config::rotation) : 0;
        samples.add(raw, analogReadMilliVolts(config::rotation));
        delay(1);
    }
    return samples.reading();
}

void report(const rotation::Reading &knob) {
    const auto &a = station.scd;
    const auto &b = station.bosch;
    Serial.printf("t=%lu OLED=0x%02X | %s #%lu ", (unsigned long)millis(), unsigned(address),
                  weather::scdName(station.variant), (unsigned long)a.samples);
    if (a.valid) Serial.printf("%u ppm %.2f C %.2f %%RH", unsigned(station.ppm), a.celsius, a.rh);
    else Serial.print("--");
    Serial.printf(" | %s #%lu ", weather::boschName(station.chip), (unsigned long)b.samples);
    if (b.valid) {
        Serial.printf("%.2f hPa %.2f C", station.hPa, b.celsius);
        if (station.hasHumidity()) Serial.printf(" %.2f %%RH", b.rh);
    } else {
        Serial.print("--");
    }
    Serial.printf(" | GPIO%u ADC %u %u mV %u%% P-P %u\n", unsigned(config::rotation),
                  unsigned(knob.adc), unsigned(knob.mv), unsigned(knob.scale(100)),
                  unsigned(knob.span));
    Serial.printf("VIEW %u slots=%d\n", unsigned(selected) + 1, history.size());
}

// Send the last 128x64 framebuffer, one SSD1306 page per line, for USB diagnostics.
void dumpFrame() {
    const uint8_t *p = oled.getBufferPtr();
    constexpr char hex[] = "0123456789ABCDEF";
    for (int page = 0; page < 8; ++page) {
        char line[257];
        for (int x = 0; x < 128; ++x, ++p) {
            line[2 * x] = hex[*p >> 4];
            line[2 * x + 1] = hex[*p & 15];
        }
        line[256] = 0;
        Serial.printf("FRAME %d %s\n", page, line);
    }
}
}  // namespace

void setup() {
    Serial.begin(115200);
    pinMode(config::rotation, INPUT);
    analogReadResolution(12);
    analogSetAttenuation(ADC_11db);
    delay(100);
    checkScreen();
    lastPoll = millis() - 1000;
}

void loop() {
    // Bound the work triggered by a noisy USB terminal, especially frame dumps.
    int command = -1;
    if (Serial.available() && millis() - lastCommand >= 250) {
        command = Serial.read();
        lastCommand = millis();
    }
    if (command == 's') checkWiring();
    if (command == 'f' && address) dumpFrame();
    // Inspect all four views over USB without taking over the physical knob.
    if (address && command >= '1' && command <= '4' && history.size()) {
        screen::draw(oled.getU8g2(), history, dashboard::Metric(command - '1'));
        dumpFrame();
        screen::draw(oled.getU8g2(), history, selected);
    }
    const uint32_t now = millis();
    const bool poll = now - lastPoll >= 1000;
    if (poll) {
        lastPoll = now;
        checkScreen();
        if (wireReady) weather::poll(station);
        else station.scd.valid = station.bosch.valid = false;
        history.record(millis(), dashboard::Values::from(station));
    }
    const bool reportDue = poll && Serial;
    const auto knob = sample(reportDue);
    const auto previous = selected;
    selected = selector.update(knob.mv);
    if (address && (poll || previous != selected || command == 's')) {
        screen::draw(oled.getU8g2(), history, selected);
        oled.sendBuffer();
    }
    if (reportDue) report(knob);
    delay(20);
}
