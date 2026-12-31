#pragma once

#include <math.h>
#include <stdint.h>

#include "rotation.h"
#include "weather.h"
#include "trend.h"

namespace dashboard {
// The order is shared by the potentiometer, display rows and serial diagnostics.
enum Metric : uint8_t { co2, pressure, temperature, humidity, count };

constexpr trend::Rule rules[count] = {
    {5, 30.f},   // CO2, ppm
    {30, .3f},   // pressure, hPa (before display rounding)
    {10, .2f},   // temperature, degrees C
    {10, 1.5f},  // relative humidity, percentage points
};

class Selector {
 public:
    Metric update(uint16_t mv) {
        constexpr int step = rotation::supplyMv / count;
        constexpr int band = rotation::supplyMv / 50;  // 2% on each side.
        if (!initialized_) {
            index_ = mv < rotation::supplyMv ? mv / step : count - 1;
            initialized_ = true;
        }
        while (index_ < count - 1 && mv >= (index_ + 1) * step + band) ++index_;
        while (index_ > 0 && mv < index_ * step - band) --index_;
        return static_cast<Metric>(index_);
    }

 private:
    int index_ = 0;
    bool initialized_ = false;
};

struct Values {
    float field[count] = {NAN, NAN, NAN, NAN};

    static Values from(const weather::Station &s) {
        Values result;
        if (s.scd.valid) {
            result.field[co2] = s.ppm;
            result.field[humidity] = s.scd.rh;
        }
        if (s.bosch.valid) {
            result.field[pressure] = s.hPa;
            result.field[temperature] = s.bosch.celsius;
            // Prefer a valid BME280 reading. A BMP280 has no humidity channel.
            if (s.hasHumidity()) result.field[humidity] = s.bosch.rh;
        }
        return result;
    }
};

struct Trace {
    static constexpr int columns = 125;
    float points[columns];
    int size = 0;
    float low = 0;
    float high = 0;
};

class History {
 public:
    static constexpr uint32_t interval = 5000;
    static constexpr int capacity = 3600000 / interval + 1;

    static_assert(interval * trend::Estimator::perMinute == 60000, "Trend sample rate");

    trend::Direction direction(Metric metric) const {
        if (!isfinite(current().field[metric])) return trend::Direction::unknown;
        return indicators_[metric].value();
    }

    // The open five-second slot always contains the latest readings.
    void record(uint32_t now, const Values &values) {
        // A recovered metric must earn fresh trend confirmations.
        for (int i = 0; i < count; ++i) {
            if (!isfinite(values.field[i])) indicators_[i] = {};
        }
        if (!size_) {
            start_ = now;
            append(values);
            return;
        }
        const uint32_t steps = (now - start_) / interval;
        if (!steps) {
            data_[head_] = values;
            return;
        }
        start_ += steps * interval;
        if (steps > 1) {
            for (auto &indicator : indicators_) indicator = {};
        }
        if (steps >= capacity) {
            size_ = 0;
            phase_ = 0;
        } else {
            for (uint32_t i = 1; i < steps; ++i) append({});
        }
        append(values);
        // Count completed slots, even after the hour-long buffer is full.
        // Never treat a jump forward in time as multiple confirmations.
        constexpr int cadence = 30000 / interval;
        phase_ += steps;
        if (phase_ >= cadence) {
            phase_ %= cadence;
            updateTrends();
        }
    }

    int size() const { return size_; }
    const Values &current() const { return data_[head_]; }

    // Stretch the elapsed history across the screen until the first hour is full.
    // When several readings share a pixel, average them but preserve gaps and
    // keep the rightmost point equal to the displayed value.
    void trace(Metric metric, Trace &out) const {
        int first = 0;
        while (first < size_ && !isfinite(at(first).field[metric])) ++first;
        const int n = size_ - first;
        out.size = n < Trace::columns ? n : Trace::columns;
        bool initial = true;
        for (int x = 0; x < out.size; ++x) {
            const int begin = x * n / out.size;
            const int end = (x + 1) * n / out.size;
            float sum = 0;
            for (int k = begin; k < end; ++k) sum += at(first + k).field[metric];
            const float v = x == out.size - 1 ? current().field[metric] : sum / (end - begin);
            out.points[x] = v;
            if (!isfinite(v)) continue;
            if (initial || v < out.low) out.low = v;
            if (initial || v > out.high) out.high = v;
            initial = false;
        }
    }

 private:
    void updateTrends() {
        for (int i = 0; i < count; ++i) {
            const auto rule = rules[i];
            const int start = size_ - 1 - rule.minutes * trend::Estimator::perMinute;
            float change = NAN;
            if (start >= 0 && isfinite(current().field[i]) &&
                isfinite(at(size_ - 2).field[i])) {
                change = estimator_.change(rule.minutes, [&](int slot) {
                    return at(start + slot).field[i];
                });
            }
            indicators_[i].update(change, rule.threshold);
        }
    }

    void append(const Values &v) {
        head_ = (head_ + 1) % capacity;
        data_[head_] = v;
        if (size_ < capacity) ++size_;
    }

    const Values &at(int i) const {
        return data_[(head_ + capacity + 1 - size_ + i) % capacity];
    }

    trend::Estimator estimator_;
    trend::Indicator indicators_[count];
    int phase_ = 0;
    Values data_[capacity];
    int size_ = 0;
    int head_ = capacity - 1;
    uint32_t start_ = 0;
};
}  // namespace dashboard
