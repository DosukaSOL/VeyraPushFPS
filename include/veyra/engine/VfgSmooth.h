#pragma once
#include <algorithm>
#include <cstdint>

namespace veyra::engine {
// A single 3-tick gap in a 2-tick cadence. Never bridge a discontinuity.
constexpr bool smoothLongPair(int64_t interval, int64_t nominal, bool continuous) {
    return nominal > 0 && continuous && interval > nominal * 5 / 4 && interval <= nominal * 7 / 4;
}

inline bool smoothFits(double intervalMs, double firstDueMs, double lastDueMs,
                       double queueMs, double base, double single, double elapsed, double blit) {
    if (single <= 0 || queueMs > intervalMs * .35 || base + 2 * single + blit > intervalMs * 1.04)
        return false;
    const double left = queueMs + base - std::clamp(elapsed, 0.0, base);
    return firstDueMs + 10 >= left + single + blit && lastDueMs + 10 >= left + 2 * single + blit;
}
}
