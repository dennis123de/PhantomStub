#ifndef PHANTOMSTUB_FAULTS_H
#define PHANTOMSTUB_FAULTS_H

#include <stdint.h>
#include <stddef.h>

#include "phantomstub/error.h"
#include "phantomstub/prng.h"
#include "phantomstub/device_state.h"

typedef enum {
    PS_FAULT_NONE = 0,
    PS_FAULT_DELAY,
    PS_FAULT_NEVER_REPLY,
    PS_FAULT_ERROR_CODE,
    PS_FAULT_PARTIAL_READ,
    PS_FAULT_STUCK_VALUE,
    PS_FAULT_OUT_OF_RANGE,
    PS_FAULT_CORRUPT_VALUE,
    PS_FAULT_DISAPPEAR,
    PS_FAULT_REAPPEAR,
    PS_FAULT_PULSE_DROP,
    PS_FAULT_EVENT_DROP
} ps_fault_kind_t;

#define PS_FAULT_EIO 5
#define PS_FAULT_ETIMEDOUT 62

/* Compatibility names retained for callers using the scaffold enum names. */
#define PS_FAULT_ERRNO PS_FAULT_ERROR_CODE
#define PS_FAULT_SHORT_READ PS_FAULT_PARTIAL_READ

typedef struct {
    ps_fault_kind_t kind;
    int active;
    uint64_t start_ns;
    uint64_t duration_ns;
    uint64_t delay_ns;
    int error_code;
    double probability;
    size_t read_bytes;
    double stuck_value;
    double minimum_value;
    double maximum_value;
    double corruption_probability;
    double last_value;
    int has_last_value;
    uint64_t dropped_count;
    uint64_t delivered_count;
} ps_fault_t;

typedef struct {
    ps_fault_t *fault;
    uint64_t start_ns;
    uint64_t end_ns;
    uint64_t call_start;
    uint64_t call_end;
    ps_device_state_t state;
    ps_device_state_t target_state;
    double probability;
    uint64_t call_count;
    int state_match_enabled;
    int probability_enabled;
    int fired;
} ps_fault_trigger_t;

const char *ps_fault_kind_name(ps_fault_kind_t kind);
ps_err_t ps_fault_init(ps_fault_t *fault, ps_fault_kind_t kind);
ps_err_t ps_fault_apply_value(ps_fault_t *fault, double input,
                              ps_prng_t *rng, double *out_value);
ps_err_t ps_fault_trigger_init(ps_fault_trigger_t *trigger, ps_fault_t *fault);
ps_err_t ps_fault_trigger_evaluate(ps_fault_trigger_t *trigger,
                                   ps_device_state_machine_t *machine,
                                   uint64_t now_ns, ps_prng_t *rng);
void ps_fault_trigger_reset(ps_fault_trigger_t *trigger);

ps_err_t ps_fault_reply_schedule(const ps_fault_t *fault,
                                 uint64_t now_ns, uint64_t timeout_ns,
                                 int *reply, uint64_t *reply_at_ns);
ps_err_t ps_fault_apply_io(const ps_fault_t *fault, size_t requested_bytes,
                           int *out_error, size_t *out_bytes);
ps_err_t ps_fault_drop_evaluate(ps_fault_t *fault, ps_prng_t *rng,
                                int *out_dropped);
ps_err_t ps_fault_pulse_evaluate(ps_fault_t *fault, ps_prng_t *rng,
                                 uint64_t now_ns,
                                 uint64_t *out_delivery_ns,
                                 int *out_dropped);

#endif /* PHANTOMSTUB_FAULTS_H */
