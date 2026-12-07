#include "phantomstub/behavior.h"
#include <stddef.h>

ps_err_t ps_behavior_init(ps_behavior_t *beh, ps_behavior_kind_t kind) {
    if (beh == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    beh->kind = kind;
    beh->value = 0.0;
    return PS_OK;
}

double ps_behavior_sample(ps_behavior_t *beh, double t_sec) {
    (void)t_sec;
    if (beh == NULL) {
        return 0.0;
    }
    return beh->value;
}
