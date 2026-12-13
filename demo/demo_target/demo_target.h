#ifndef DEMO_TARGET_H
#define DEMO_TARGET_H

#include <stdint.h>

typedef enum {
    DEMO_STATE_NORMAL = 0,
    DEMO_STATE_DEGRADED,
    DEMO_STATE_FAILED,
    DEMO_STATE_RECOVERED
} demo_target_state_t;

typedef struct {
    double minimum;
    double maximum;
    double fallback;
    uint32_t watchdog_timeout_ms;
    uint64_t elapsed_ms;
    uint32_t missed_updates;
    demo_target_state_t state;
} demo_target_t;

int demo_target_init(demo_target_t *target, double minimum,
                    double maximum, double fallback,
                    uint32_t watchdog_timeout_ms);
int demo_target_update(demo_target_t *target, double value,
                       uint64_t elapsed_ms);
double demo_target_output(const demo_target_t *target);

#endif /* DEMO_TARGET_H */
