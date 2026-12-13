#include "demo_target.h"

#include <math.h>
#include <stddef.h>

int demo_target_init(demo_target_t *target, double minimum,
                     double maximum, double fallback,
                     uint32_t watchdog_timeout_ms) {
    if (target == NULL || !isfinite(minimum) || !isfinite(maximum) ||
        !isfinite(fallback) || minimum >= maximum ||
        fallback < minimum || fallback > maximum ||
        watchdog_timeout_ms == 0U) {
        return -1;
    }
    target->minimum = minimum;
    target->maximum = maximum;
    target->fallback = fallback;
    target->watchdog_timeout_ms = watchdog_timeout_ms;
    target->elapsed_ms = 0U;
    target->missed_updates = 0U;
    target->state = DEMO_STATE_NORMAL;
    return 0;
}

int demo_target_update(demo_target_t *target, double value,
                       uint64_t elapsed_ms) {
    if (target == NULL || !isfinite(value) ||
        elapsed_ms < target->elapsed_ms) {
        return -1;
    }
    if (elapsed_ms - target->elapsed_ms >
        (uint64_t)target->watchdog_timeout_ms) {
        target->missed_updates++;
        target->state = DEMO_STATE_FAILED;
    } else if (value < target->minimum || value > target->maximum) {
        target->missed_updates++;
        target->state = DEMO_STATE_DEGRADED;
    } else if (target->state == DEMO_STATE_DEGRADED ||
               target->state == DEMO_STATE_FAILED) {
        target->missed_updates = 0U;
        target->state = DEMO_STATE_RECOVERED;
    } else {
        target->state = DEMO_STATE_NORMAL;
    }
    target->elapsed_ms = elapsed_ms;
    return 0;
}

double demo_target_output(const demo_target_t *target) {
    if (target == NULL) {
        return 0.0;
    }
    if (target->state == DEMO_STATE_FAILED ||
        target->state == DEMO_STATE_DEGRADED) {
        return target->fallback;
    }
    return target->fallback;
}
