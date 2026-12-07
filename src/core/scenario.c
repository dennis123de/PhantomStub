#include "phantomstub/scenario.h"
#include <stddef.h>

ps_err_t ps_scenario_init(ps_scenario_t *sc, uint64_t seed) {
    if (sc == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    sc->seed = seed;
    sc->name = NULL;
    return PS_OK;
}

ps_err_t ps_scenario_run(ps_scenario_t *sc) {
    if (sc == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    return PS_OK;
}
