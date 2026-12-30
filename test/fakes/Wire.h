#pragma once
#include <cstddef>
#include <cstdint>

struct FakeWire {
    uint8_t registers[256]{};
    uint8_t address{}, reg{};
    int bytes{};
    bool shortRead = false;
    void beginTransmission(uint8_t addr) { address = addr; bytes = 0; }
    size_t write(uint8_t b) {
        if (!bytes++) reg = b;
        else if (address == 0x76) registers[reg] = b;
        return 1;
    }
    uint8_t endTransmission(bool = true) { return address == 0x77 ? 2 : 0; }
    size_t requestFrom(uint8_t, size_t n) { return shortRead && reg == 0xf7 ? n - 1 : n; }
    int read() { return registers[reg++]; }
};
inline FakeWire Wire;
