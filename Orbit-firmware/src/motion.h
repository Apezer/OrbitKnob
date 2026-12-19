#pragma once
#include <stdint.h>

struct Motion {
    uint16_t raw = 0;
    int64_t counts = 0;
    float rpm = 0;
    bool valid = false;

    void reset() { *this = Motion{}; }

    void update(uint16_t angle, uint32_t now) {
        if (!valid) {
            raw = angle;
            valid = true;
            windowStart = now;
        }
        int delta = int(angle) - raw;
        if (delta > 2048) delta -= 4096;
        if (delta < -2048) delta += 4096;
        counts += delta;
        raw = angle;
        const uint32_t elapsed = now - windowStart;
        if (elapsed >= 100) {
            const int64_t distance = counts - windowCounts;
            rpm = (distance >= -2 && distance <= 2) ? 0.0f :
                  distance * 60000.0f / (4096.0f * elapsed);
            windowStart = now;
            windowCounts = counts;
        }
    }

private:
    uint32_t windowStart = 0;
    int64_t windowCounts = 0;
};
