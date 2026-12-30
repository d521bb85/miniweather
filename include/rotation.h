#pragma once

#include <stdint.h>

namespace rotation {
constexpr uint16_t supplyMv = 3300;
constexpr uint16_t maxCode = 4095;

struct Reading {
    uint16_t adc;
    uint16_t mv;
    uint16_t span;  // Maximum minus minimum raw ADC code within this frame.

    uint16_t scale(uint16_t fullScale) const {
        const uint32_t limited = mv < supplyMv ? mv : supplyMv;
        return static_cast<uint16_t>((limited * fullScale + supplyMv / 2) / supplyMv);
    }
};

class Samples {
 public:
    void add(uint16_t adc, int32_t mv) {
        if (adc < low_) low_ = adc;
        if (adc > high_) high_ = adc;
        sumRaw_ += adc;
        sumMv_ += mv > 0 ? static_cast<uint32_t>(mv) : 0;
        ++count_;
    }

    Reading reading() const {
        if (!count_) return {};
        return {average(sumRaw_), average(sumMv_), static_cast<uint16_t>(high_ - low_)};
    }

 private:
    uint16_t average(uint32_t sum) const {
        return static_cast<uint16_t>((sum + count_ / 2) / count_);
    }

    uint16_t low_ = maxCode;
    uint16_t high_ = 0;
    uint32_t sumRaw_ = 0;
    uint32_t sumMv_ = 0;
    uint32_t count_ = 0;
};
}  // namespace rotation
