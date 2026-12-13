#include "phantomstub/faults.h"
#include <math.h>
#include <stddef.h>

ps_err_t ps_fault_trigger_init(ps_fault_trigger_t *trigger, ps_fault_t *fault) {
    if (trigger == NULL || fault == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    trigger->fault = fault;
    trigger->start_ns = 0U;
    trigger->end_ns = 0U;
    trigger->call_start = 0U;
    trigger->call_end = 0U;
    trigger->state = PS_DEVICE_STATE_READY;
    trigger->target_state = PS_DEVICE_STATE_READY;
    trigger->probability = 1.0;
    trigger->call_count = 0U;
    trigger->state_match_enabled = 0;
    trigger->probability_enabled = 0;
    trigger->fired = 0;
    fault->active = 0;
    return PS_OK;
}

void ps_fault_trigger_reset(ps_fault_trigger_t *trigger) {
    if (trigger == NULL) {
        return;
    }
    trigger->call_count = 0U;
    trigger->fired = 0;
    if (trigger->fault != NULL) {
        trigger->fault->active = 0;
    }
}

ps_err_t ps_fault_trigger_evaluate(ps_fault_trigger_t *trigger,
                                   ps_device_state_machine_t *machine,
                                   uint64_t now_ns, ps_prng_t *rng) {
    ps_device_state_t current;
    ps_err_t err;
    int time_match = 1;
    int count_match = 1;
    int state_match = 1;
    int probability_match = 1;

    if (trigger == NULL || trigger->fault == NULL || machine == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    if (!isfinite(trigger->probability) ||
        trigger->probability < 0.0 ||
        trigger->probability > 1.0) {
        return PS_ERR_INVALID_ARG;
    }
    err = ps_device_state_get(machine, &current);
    if (err != PS_OK) {
        return err;
    }
    trigger->call_count++;
    if (trigger->end_ns != 0U && now_ns > trigger->end_ns) {
        trigger->fault->active = 0;
        return PS_OK;
    }
    if (trigger->start_ns != 0U) {
        time_match = now_ns >= trigger->start_ns;
    }
    if (trigger->end_ns != 0U) {
        time_match = time_match && now_ns <= trigger->end_ns;
    }
    if (trigger->call_start != 0U ||
        trigger->call_end != 0U) {
        count_match =
            trigger->call_count >= trigger->call_start &&
            (trigger->call_end == 0U ||
             trigger->call_count <= trigger->call_end);
    }
    if (trigger->state_match_enabled) {
        state_match = current == trigger->state;
    }
    if (trigger->probability_enabled) {
        if (rng == NULL) {
            return PS_ERR_INVALID_ARG;
        }
        probability_match =
            ps_prng_next_unit(rng) < trigger->probability;
    }
    if (time_match && count_match && state_match && probability_match) {
        trigger->fault->active = 1;
        trigger->fired = 1;
        if (trigger->target_state != current) {
            err = ps_device_state_transition(machine, trigger->target_state);
            if (err != PS_OK) {
                return err;
            }
        }
    } else {
        trigger->fault->active = 0;
    }
    return PS_OK;
}

#include <math.h>
#include <stddef.h>
#include <string.h>

ps_err_t ps_fault_init(ps_fault_t *fault, ps_fault_kind_t kind) {
    if (fault == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    switch (kind) {
        case PS_FAULT_NONE:
        case PS_FAULT_DELAY:
        case PS_FAULT_NEVER_REPLY:
        case PS_FAULT_ERROR_CODE:
        case PS_FAULT_PARTIAL_READ:
        case PS_FAULT_STUCK_VALUE:
        case PS_FAULT_OUT_OF_RANGE:
        case PS_FAULT_CORRUPT_VALUE:
        case PS_FAULT_DISAPPEAR:
        case PS_FAULT_REAPPEAR:
        case PS_FAULT_PULSE_DROP:
        case PS_FAULT_EVENT_DROP:
            break;
        default:
            return PS_ERR_INVALID_ARG;
    }
    fault->kind = kind;
    fault->active = 0;
    fault->start_ns = 0U;
    fault->duration_ns = 0U;
    fault->delay_ns = 0U;
    fault->error_code = 0;
    fault->probability = 1.0;
    fault->read_bytes = 0U;
    fault->stuck_value = 0.0;
    fault->minimum_value = 0.0;
    fault->maximum_value = 0.0;
    fault->corruption_probability = 1.0;
    fault->last_value = 0.0;
    fault->has_last_value = 0;
    fault->dropped_count = 0U;
    fault->delivered_count = 0U;
    return PS_OK;
}

ps_err_t ps_fault_apply_value(ps_fault_t *fault, double input,
                              ps_prng_t *rng, double *out_value) {
    double output;

    if (fault == NULL || out_value == NULL || !isfinite(input)) {
        return PS_ERR_INVALID_ARG;
    }
    if (!fault->active) {
        *out_value = input;
        fault->last_value = input;
        fault->has_last_value = 1;
        return PS_OK;
    }

    output = input;
    switch (fault->kind) {
        case PS_FAULT_STUCK_VALUE:
            if (fault->stuck_value != 0.0) {
                output = fault->stuck_value;
            } else if (fault->has_last_value) {
                output = fault->last_value;
            } else {
                output = input;
                fault->has_last_value = 1;
            }
            fault->last_value = output;
            break;
        case PS_FAULT_OUT_OF_RANGE:
            if (!isfinite(fault->minimum_value) ||
                !isfinite(fault->maximum_value) ||
                fault->minimum_value > fault->maximum_value) {
                return PS_ERR_INVALID_ARG;
            }
            if (output < fault->minimum_value) {
                output = fault->minimum_value;
            } else if (output > fault->maximum_value) {
                output = fault->maximum_value;
            } else {
                output = fault->maximum_value +
                         (fault->maximum_value - fault->minimum_value);
            }
            break;
        case PS_FAULT_CORRUPT_VALUE:
            if (rng == NULL ||
                !isfinite(fault->corruption_probability) ||
                fault->corruption_probability < 0.0 ||
                fault->corruption_probability > 1.0) {
                return PS_ERR_INVALID_ARG;
            }
            if (ps_prng_next_unit(rng) < fault->corruption_probability) {
                uint64_t bits;
                memcpy(&bits, &output, sizeof(bits));
                bits ^= 1ULL << (ps_prng_next_u64(rng) & 63U);
                memcpy(&output, &bits, sizeof(output));
            }
            break;
        default:
            break;
    }
    if (!isfinite(output)) {
        return PS_ERR_INVALID_ARG;
    }
    *out_value = output;
    fault->last_value = output;
    fault->has_last_value = 1;
    return PS_OK;
}

ps_err_t ps_fault_reply_schedule(const ps_fault_t *fault,
                                 uint64_t now_ns, uint64_t timeout_ns,
                                 int *reply, uint64_t *reply_at_ns) {
    uint64_t ready_ns;
    if (fault == NULL || reply == NULL || reply_at_ns == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    if (!fault->active) {
        *reply = 1;
        *reply_at_ns = now_ns;
        return PS_OK;
    }
    if (fault->kind == PS_FAULT_NEVER_REPLY) {
        *reply = 0;
        if (timeout_ns == 0U) {
            *reply_at_ns = now_ns;
        } else if (UINT64_MAX - now_ns < timeout_ns) {
            return PS_ERR_INVALID_ARG;
        } else {
            *reply_at_ns = now_ns + timeout_ns;
        }
        return PS_OK;
    }
    if (fault->kind == PS_FAULT_DELAY) {
        if (UINT64_MAX - now_ns < fault->delay_ns) {
            return PS_ERR_INVALID_ARG;
        }
        ready_ns = now_ns + fault->delay_ns;
        if (timeout_ns != 0U &&
            (UINT64_MAX - now_ns < timeout_ns ||
             ready_ns > now_ns + timeout_ns)) {
            *reply = 0;
            *reply_at_ns = now_ns + timeout_ns;
            return PS_OK;
        }
        *reply = 1;
        *reply_at_ns = ready_ns;
        return PS_OK;
    }
    *reply = 1;
    *reply_at_ns = now_ns;
    return PS_OK;
}

ps_err_t ps_fault_apply_io(const ps_fault_t *fault, size_t requested_bytes,
                           int *out_error, size_t *out_bytes) {
    if (fault == NULL || out_error == NULL || out_bytes == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    *out_error = 0;
    *out_bytes = requested_bytes;
    if (!fault->active) {
        return PS_OK;
    }
    if (fault->kind == PS_FAULT_ERROR_CODE) {
        if (fault->error_code != PS_FAULT_EIO &&
            fault->error_code != PS_FAULT_ETIMEDOUT &&
            fault->error_code <= 0) {
            return PS_ERR_INVALID_ARG;
        }
        *out_error = fault->error_code;
        *out_bytes = 0U;
        return PS_OK;
    }
    if (fault->kind == PS_FAULT_PARTIAL_READ) {
        if (fault->read_bytes > requested_bytes) {
            return PS_ERR_INVALID_ARG;
        }
        *out_bytes = fault->read_bytes;
        return PS_OK;
    }
    return PS_OK;
}

ps_err_t ps_fault_drop_evaluate(ps_fault_t *fault, ps_prng_t *rng,
                                int *out_dropped) {
    int dropped;
    if (fault == NULL || rng == NULL || out_dropped == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    if (fault->kind != PS_FAULT_PULSE_DROP &&
        fault->kind != PS_FAULT_EVENT_DROP) {
        return PS_ERR_INVALID_ARG;
    }
    if (!isfinite(fault->probability) ||
        fault->probability < 0.0 ||
        fault->probability > 1.0) {
        return PS_ERR_INVALID_ARG;
    }
    dropped = fault->active &&
              ps_prng_next_unit(rng) < fault->probability;
    if (dropped) {
        fault->dropped_count++;
    } else {
        fault->delivered_count++;
    }
    *out_dropped = dropped;
    return PS_OK;
}

ps_err_t ps_fault_pulse_evaluate(ps_fault_t *fault, ps_prng_t *rng,
                                 uint64_t now_ns,
                                 uint64_t *out_delivery_ns,
                                 int *out_dropped) {
    int dropped;
    ps_err_t err;
    if (fault == NULL || out_delivery_ns == NULL || out_dropped == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    err = ps_fault_drop_evaluate(fault, rng, &dropped);
    if (err != PS_OK) {
        return err;
    }
    *out_dropped = dropped;
    if (dropped) {
        *out_delivery_ns = 0U;
        return PS_OK;
    }
    if (UINT64_MAX - now_ns < fault->delay_ns) {
        return PS_ERR_INVALID_ARG;
    }
    *out_delivery_ns = now_ns + fault->delay_ns;
    return PS_OK;
}

const char *ps_fault_kind_name(ps_fault_kind_t kind) {
    switch (kind) {
        case PS_FAULT_NONE:          return "none";
        case PS_FAULT_DELAY:         return "delay";
        case PS_FAULT_NEVER_REPLY:   return "never_reply";
        case PS_FAULT_ERROR_CODE:    return "error_code";
        case PS_FAULT_PARTIAL_READ:  return "partial_read";
        case PS_FAULT_STUCK_VALUE:   return "stuck_value";
        case PS_FAULT_OUT_OF_RANGE:  return "out_of_range";
        case PS_FAULT_CORRUPT_VALUE: return "corrupt_value";
        case PS_FAULT_DISAPPEAR:     return "disappear";
        case PS_FAULT_REAPPEAR:      return "reappear";
        case PS_FAULT_PULSE_DROP:    return "pulse_drop";
        case PS_FAULT_EVENT_DROP:    return "event_drop";
        default:                     return "unknown";
    }
}
