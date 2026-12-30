#include <cassert>
#include <cstdio>

#include "button.h"
#include "config.h"

int main() {
    Button button(config::debounceMs);
    constexpr uint32_t d = config::debounceMs;

    // An isolated glitch and bouncing leading edge.
    button.begin(false, 0);
    assert(!button.update(true, 1));
    assert(!button.update(false, 3));
    assert(!button.update(false, 100));
    assert(!button.update(true, 101));
    assert(!button.update(false, 105));
    assert(!button.update(true, 110));
    assert(!button.update(true, 110 + d - 1));
    assert(button.update(true, 110 + d));
    assert(!button.update(true, 5000));

    // Bouncing release must not retrigger. A second press still works.
    assert(!button.update(false, 5010));
    assert(!button.update(true, 5013));
    assert(!button.update(false, 5020));
    assert(!button.update(false, 5020 + d));
    assert(!button.update(true, 6000));
    assert(button.update(true, 6000 + d));

    // Holding the button on power-up must not create a phantom press.
    button.begin(true, 0);
    assert(!button.update(true, 1000));
    assert(!button.update(false, 1001));
    assert(!button.update(false, 1001 + d));

    // millis() wraps after about 49.7 days.
    const uint32_t edge = UINT32_MAX - 10;
    assert(!button.update(true, edge));
    assert(!button.update(true, edge + d - 1));
    assert(button.update(true, edge + d));
    std::puts("Button OK: glitches, press, hold, release, repeat, startup, wrap");
}
