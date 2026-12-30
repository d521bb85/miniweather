#pragma once

#include <stdint.h>

// Call update() with true for a closed contact. Only a stable press emits an event.
class Button {
 public:
    explicit Button(uint32_t debounceMs) : debounceMs_(debounceMs) {}

    void begin(bool pressed, uint32_t now) {
        stable_ = sample_ = pressed;
        changedAt_ = now;
    }

    bool update(bool pressed, uint32_t now) {
        if (pressed != sample_) {
            sample_ = pressed;
            changedAt_ = now;
        }
        if (sample_ == stable_ || now - changedAt_ < debounceMs_) {
            return false;
        }
        stable_ = sample_;
        return stable_;
    }

 private:
    const uint32_t debounceMs_;
    uint32_t changedAt_ = 0;
    bool stable_ = false;
    bool sample_ = false;
};
