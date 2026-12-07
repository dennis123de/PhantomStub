#ifndef PHANTOMSTUB_BEHAVIOR_H
#define PHANTOMSTUB_BEHAVIOR_H

#include "phantomstub/error.h"

typedef enum {
    PS_BEHAVIOR_CONSTANT = 0,
    PS_BEHAVIOR_RAMP,
    PS_BEHAVIOR_SINE,
    PS_BEHAVIOR_STEP,
    PS_BEHAVIOR_SCRIPTED,
    PS_BEHAVIOR_REPLAY
} ps_behavior_kind_t;

typedef struct {
    ps_behavior_kind_t kind;
    double value;
} ps_behavior_t;

ps_err_t ps_behavior_init(ps_behavior_t *beh, ps_behavior_kind_t kind);
double ps_behavior_sample(ps_behavior_t *beh, double t_sec);

#endif /* PHANTOMSTUB_BEHAVIOR_H */
