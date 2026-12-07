#ifndef PHANTOMSTUB_SCENARIO_H
#define PHANTOMSTUB_SCENARIO_H

#include <stdint.h>
#include "phantomstub/error.h"

typedef struct {
    uint64_t seed;
    const char *name;
} ps_scenario_t;

ps_err_t ps_scenario_init(ps_scenario_t *sc, uint64_t seed);
ps_err_t ps_scenario_run(ps_scenario_t *sc);

#endif /* PHANTOMSTUB_SCENARIO_H */
