#include <cassert>
#include <cstdio>
#include "dashboard.h"

using namespace dashboard;

void testTrends() {
    using trend::Direction;
    // Exercise confirmation, hysteresis, direct reversals and data loss.
    trend::Indicator filter;
    filter.update(31, 30);
    assert(filter.value() == Direction::unknown);
    filter.update(32, 30);
    assert(filter.value() == Direction::rising);
    filter.update(19, 30);
    filter.update(19, 30);
    assert(filter.value() == Direction::rising);
    filter.update(15, 30);
    filter.update(14, 30);
    assert(filter.value() == Direction::steady);
    filter.update(-40, 30);
    assert(filter.value() == Direction::steady);
    filter.update(-40, 30);
    assert(filter.value() == Direction::falling);
    filter.update(40, 30);
    filter.update(40, 30);
    assert(filter.value() == Direction::rising);
    filter.update(NAN, 30);
    assert(filter.value() == Direction::unknown);

    // Simulate more than one hour, including rollover of millis(). Pressure
    // stays in a single display integer, but its sub-hPa trend is measurable.
    History history;
    const uint32_t start = UINT32_MAX - 90000;
    for (int i = 0; i <= 800; ++i) {
        const float noise = (i % 2 == 0) ? .02f : -.02f;
        Values v;
        v.field[co2] = 600 + i;
        v.field[temperature] = 24.f - .004f * i;
        v.field[humidity] = 45.f + noise + (i % 73 == 0 ? 20.f : 0.f);
        v.field[pressure] = 988.56f + .0011f * i + noise;
        history.record(start + i * History::interval, v);
        // Repeated updates to the open slot must not count as confirmations.
        history.record(start + i * History::interval + 1100, v);
        for (int m = 0; m < count; ++m) {
            const auto expected = m == humidity ? Direction::steady :
                                  m == temperature ? Direction::falling : Direction::rising;
            const bool ready = i >= rules[m].minutes * 12 + 6;
            assert(history.direction(Metric(m)) == (ready ? expected : Direction::unknown));
        }
    }
    assert(history.size() == History::capacity);
    // A short dropout within one slot must invalidate the old arrow.
    Values last = history.current();
    Values missing = last;
    missing.field[co2] = NAN;
    history.record(start + 800 * History::interval + 1200, missing);
    history.record(start + 800 * History::interval + 1300, last);
    assert(history.direction(co2) == Direction::unknown);
    assert(history.direction(pressure) == Direction::rising);
    history.record(start + 801 * History::interval, {});
    assert(history.direction(co2) == Direction::unknown);
    history.record(start + 807 * History::interval, Values::from(weather::Station{}));
    history.record(start + 808 * History::interval, {{700, 990, 20, 50}});
    assert(history.direction(pressure) == Direction::unknown);
    history.record(start + 1800 * History::interval, {{701, 991, 20, 51}});
    assert(history.direction(humidity) == Direction::unknown);

    trend::Estimator estimator;
    const auto gap = [&](int missing) {
        return estimator.change(5, [=](int slot) {
            return slot >= 12 && slot < 12 + missing ? NAN : float(slot);
        });
    };
    assert(gap(12) == 48.f);  // One internal minute missing, 80% coverage.
    assert(isnan(gap(24)));
    assert(isnan(estimator.change(5, [](int i) { return i < 4 ? NAN : 100.f; })));
}

void testHumiditySources() {
    weather::Station station;
    assert(station.acceptScd(888, 21, 44));
    assert(Values::from(station).field[humidity] == 44);

    // The BMP280 supplies temperature and pressure only. RH comes from the SCD41.
    station.chip = 0x58;
    assert(station.acceptBosch(26, 995, NAN));
    auto bmp = Values::from(station);
    assert(bmp.field[pressure] == 995 && bmp.field[temperature] == 26);
    assert(bmp.field[humidity] == 44 && bmp.field[co2] == 888);
    assert(station.acceptScd(901, 22, 44.5f));
    assert(Values::from(station).field[humidity] == 44.5f);

    // A stale SCD41 reading must not masquerade as current humidity.
    station.scd.valid = false;
    const auto unavailable = Values::from(station);
    assert(isnan(unavailable.field[humidity]) && isnan(unavailable.field[co2]));

    station.chip = 0x60;
    assert(station.acceptBosch(25, 1001, 48));
    assert(Values::from(station).field[humidity] == 48);
}

int main() {
    testTrends();
    testHumiditySources();
    // A stationary knob cannot oscillate between modes within the 4% gap.
    Selector knob;
    assert(knob.update(0) == co2);
    for (int step = 1; step < count; ++step) {
        const int center = step * 825;
        assert(knob.update(center + 65) == step - 1);
        assert(knob.update(center + 66) == step);
        assert(knob.update(center - 66) == step);
        assert(knob.update(center - 67) == step - 1);
        assert(knob.update(center + 100) == step);
    }
    assert(knob.update(3) == co2);
    assert(knob.update(3340) == humidity);
    assert(Selector{}.update(2050) == temperature);
    assert(Selector{}.update(990) == pressure);

    weather::Station station;
    station.chip = 0x60;
    station.acceptScd(888, 21, 44);
    station.acceptBosch(25, 1001, 48);
    auto values = Values::from(station);
    assert(values.field[co2] == 888 && values.field[pressure] == 1001);
    assert(values.field[temperature] == 25 && values.field[humidity] == 48);

    station.chip = 0x58;
    station.scd.valid = false;
    const auto unavailable = Values::from(station);
    assert(isnan(unavailable.field[humidity]) && isnan(unavailable.field[co2]));

    History history;
    Trace t;
    history.trace(co2, t);
    assert(t.size == 0);
    const uint32_t base = UINT32_MAX - 2030;
    history.record(base, unavailable);
    history.record(base + 4000, unavailable);
    assert(history.size() == 1);
    history.record(base + 5000, values);
    history.trace(co2, t);
    assert(t.size == 1 && t.points[0] == 888);
    history.record(base + 15000, values);
    history.trace(temperature, t);
    assert(t.size == 4 && isnan(t.points[2]) && t.low == 25 && t.high == 25);
    history.trace(co2, t);
    assert(t.size == 3 && isnan(t.points[1]) && t.points[2] == 888);
    for (int i = 1; i <= 1500; ++i) {
        values.field[co2] = i;
        history.record(base + 15000 + 5000 * i, values);
    }
    assert(history.size() == 721);
    history.trace(co2, t);
    assert(t.size == 125 && t.low >= 780 && t.low < 786 && t.high == 1500);
    for (int i = 1; i < t.size; ++i) assert(t.points[i] > t.points[i - 1]);
    history.trace(humidity, t);
    assert(t.size == 125 && t.low == 48 && t.high == 48);
    history.record(base + 15000 + 5000 * 2300, unavailable);
    history.trace(co2, t);
    assert(t.size == 0 && history.size() == 1);
    std::puts("Dashboard OK: selector, data sources, gaps, overflow, hourly window, trend filtering");
}
