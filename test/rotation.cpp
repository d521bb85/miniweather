#include <cassert>
#include <cstdio>
#include "rotation.h"

int main() {
    rotation::Samples set;
    assert(set.reading().scale(100) == 0);
    set.add(2020, 1600);
    set.add(2076, 1700);
    const auto half = set.reading();
    assert(half.mv == 1650 && half.adc == 2048 && half.span == 56);
    assert(half.scale(100) == 50 && half.scale(122) == 61);

    rotation::Samples rails;
    rails.add(0, 0);
    assert(rails.reading().span == 0);
    rails.add(4095, 3300);
    assert(rails.reading().span == 4095);
    assert(rails.reading().scale(100) == 50);
    rotation::Samples full;
    for (int i = 0; i < 64; ++i) full.add(4095, 3340);
    assert(full.reading().scale(100) == 100 && full.reading().scale(122) == 122);
    assert(full.reading().mv == 3340 && full.reading().span == 0);
    for (uint16_t mv = 0; mv <= 3300; ++mv) {
        const rotation::Reading v{0, mv, 0};
        assert(v.scale(100) <= 100 && v.scale(122) <= 122);
        if (mv == 3300) assert(v.scale(100) == 100);
    }
    std::puts("Rotation OK: mean, span, scale, endpoints, saturation");
}
