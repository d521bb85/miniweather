#include <Arduino.h>
#include <Wire.h>

#include "button.h"
#include "config.h"

namespace {
Button button(config::debounceMs);
uint32_t presses = 0;
bool busReady = false;
bool monitorOpen = false;
bool startupScan = true;
uint8_t nextAddress = 0;
uint8_t found = 0;

bool pressed() {
    return digitalRead(config::button) == LOW;
}

void describeBosch(uint8_t address) {
    // Read the chip ID register without changing the sensor's configuration.
    Wire.beginTransmission(address);
    Wire.write(0xD0);
    if (Wire.endTransmission(false) != 0 || Wire.requestFrom(address, 1) != 1) {
        Serial.println("sensor ID unavailable");
        return;
    }
    const int id = Wire.read();
    const char *name = id == 0x60 ? "BME280" : id == 0x58 ? "BMP280" : "unknown sensor";
    Serial.printf("%s (ID 0x%02X)\n", name, static_cast<unsigned>(id));
}

void describe(uint8_t address) {
    Serial.printf("  0x%02X  ", static_cast<unsigned>(address));
    switch (address) {
        case 0x3C:
        case 0x3D:
            Serial.println("possible OLED (controller unknown)");
            return;
        case 0x62:
            Serial.println("possible Sensirion SCD4x");
            return;
        case 0x76:
        case 0x77:
            describeBosch(address);
            return;
        default:
            Serial.println("unidentified I2C device");
    }
}

void startScan() {
    Serial.printf("\nminiweather | %s | SDA=%u SCL=%u | %lu Hz\n", ESP.getChipModel(),
                  unsigned(config::sda), unsigned(config::scl), (unsigned long)config::i2cHz);
    Serial.printf("Button GPIO%u %s | presses=%lu | send s to scan again\n",
                  unsigned(config::button), pressed() ? "LOW" : "HIGH", (unsigned long)presses);
    if (!busReady) {
        Serial.println("I2C init failed. Check wiring and reset the board.");
        return;
    }
    found = 0;
    nextAddress = 0x08;  // Skip reserved addresses.
}

// Probe one address per loop so the button stays responsive.
void scanStep() {
    if (!nextAddress) return;
    const uint8_t address = nextAddress++;
    Wire.beginTransmission(address);
    const uint8_t status = Wire.endTransmission();
    if (status == 0) {
        ++found;
        describe(address);
    } else if (status != 2) {
        Serial.printf("I2C error %u at 0x%02X. Check SDA, SCL and pull-ups.\n",
                      unsigned(status), unsigned(address));
        nextAddress = 0;
        return;
    }
    if (nextAddress == 0x78) {
        nextAddress = 0;
        Serial.printf("Scan complete. Responding addresses=%u\n", unsigned(found));
    }
}
}  // namespace

void setup() {
    pinMode(config::button, INPUT_PULLUP);
    button.begin(pressed(), millis());
    Serial.begin(115200);
    busReady = Wire.begin(config::sda, config::scl, config::i2cHz);
    Wire.setTimeOut(25);
}

void loop() {
    const uint32_t now = millis();
    if (button.update(pressed(), now)) {
        ++presses;
        Serial.printf("Button press #%lu\n", (unsigned long)presses);
    }

    const bool connected = static_cast<bool>(Serial);
    const int command = Serial.available() ? Serial.read() : -1;
    if ((startupScan && now >= 1500) || (!startupScan && connected && !monitorOpen)
        || command == 's' || command == 'S') {
        startupScan = false;
        startScan();
    }
    monitorOpen = connected;
    scanStep();
    delay(1);
}
