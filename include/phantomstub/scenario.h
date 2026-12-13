#ifndef PHANTOMSTUB_SCENARIO_H
#define PHANTOMSTUB_SCENARIO_H

#include <stdint.h>
#include <stddef.h>
#include "phantomstub/error.h"
#include "phantomstub/faults.h"
#include "phantomstub/device_state.h"

typedef struct {
    uint64_t seed;
    const char *name;
    ps_fault_t *faults;
    size_t fault_count;
    const char *device_ref;
    uint64_t duration_ns;
    uint64_t step_ns;
} ps_scenario_t;

typedef enum {
    PS_OUTCOME_RECOVERED = 0,
    PS_OUTCOME_DEGRADED,
    PS_OUTCOME_HUNG,
    PS_OUTCOME_CRASHED,
    PS_OUTCOME_WATCHDOG_FIRED
} ps_outcome_t;

typedef struct {
    ps_outcome_t outcome;
    ps_device_state_t final_state;
    double last_value;
    int value_valid;
    size_t trace_count;
    int fault_observed;
} ps_scenario_observation_t;

typedef struct {
    ps_device_state_t state;
    int state_enabled;
    double minimum;
    double maximum;
    int value_bounds_enabled;
    int require_fault;
    int require_watchdog;
} ps_scenario_expectation_t;

ps_err_t ps_scenario_init(ps_scenario_t *sc, uint64_t seed);
ps_err_t ps_scenario_run(ps_scenario_t *sc);
ps_err_t ps_scenario_load(const char *filename, ps_scenario_t *sc);
void ps_scenario_free(ps_scenario_t *sc);
ps_err_t ps_scenario_suite_run(const char **paths, size_t count,
                               const char *summary_path,
                               size_t *out_passed, size_t *out_failed);
ps_outcome_t ps_scenario_outcome_classify(
    ps_device_state_t state, int crashed, int hung, int watchdog_fired);
ps_err_t ps_scenario_observe(ps_scenario_observation_t *observation,
                             ps_device_state_t final_state,
                             double last_value, int value_valid,
                             size_t trace_count, int fault_observed);
ps_err_t ps_scenario_verify(const ps_scenario_observation_t *observation,
                            const ps_scenario_expectation_t *expectation);

#endif /* PHANTOMSTUB_SCENARIO_H */
