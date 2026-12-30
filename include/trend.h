#pragma once

#include <algorithm>
#include <math.h>
#include <stdint.h>

namespace trend {
enum class Direction : int8_t { falling = -1, steady = 0, rising = 1, unknown = 2 };

struct Rule {
    int minutes;
    float threshold;
};

class Indicator {
 public:
    Direction value() const { return shown_; }

    void update(float delta, float threshold) {
        if (!isfinite(delta)) {
            shown_ = pending_ = Direction::unknown;
            return;
        }
        const Direction sign = delta > 0 ? Direction::rising : Direction::falling;
        const float change = fabsf(delta);
        const bool keep = shown_ == sign && change > threshold * .5f;
        const Direction candidate = (change >= threshold || keep) ? sign : Direction::steady;
        if (candidate == pending_) shown_ = candidate;
        pending_ = candidate;
    }

 private:
    Direction shown_ = Direction::unknown;
    Direction pending_ = Direction::unknown;
};

// One scratch buffer for all metrics, outside the ESP32 loop task's stack.
class Estimator {
 public:
    static constexpr int maxMinutes = 30;
    static constexpr int perMinute = 12;

    // Read completed five-second slots in chronological order. The time
    // coordinates of missing minutes must not collapse across gaps.
    template <typename Sample>
    float change(int minutes, Sample sample) {
        if (minutes < 2 || minutes > maxMinutes) return NAN;
        float centers[maxMinutes];
        int used = 0;
        for (int minute = 0; minute < minutes; ++minute) {
            float values[perMinute];
            int n = 0;
            for (int i = 0; i < perMinute; ++i) {
                const float v = sample(minute * perMinute + i);
                if (isfinite(v)) values[n++] = v;
            }
            centers[minute] = n >= 9 ? median(values, n) : NAN;
            if (n >= 9) ++used;
        }
        if (used * 5 < minutes * 4 || !isfinite(centers[0]) ||
            !isfinite(centers[minutes - 1])) return NAN;

        // Theil-Sen slope of the minute medians, converted to the change
        // between the first and last minute centers.
        int n = 0;
        for (int i = 0; i < minutes; ++i) {
            if (!isfinite(centers[i])) continue;
            for (int j = i + 1; j < minutes; ++j) {
                if (isfinite(centers[j])) {
                    slopes_[n++] = (centers[j] - centers[i]) / (j - i);
                }
            }
        }
        return median(slopes_, n) * (minutes - 1);
    }

 private:
    static float median(float *v, int n) {
        std::sort(v, v + n);
        return (v[(n - 1) / 2] + v[n / 2]) * .5f;
    }

    float slopes_[maxMinutes * (maxMinutes - 1) / 2];
};
}  // namespace trend
