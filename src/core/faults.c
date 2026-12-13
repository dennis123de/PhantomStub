#include "phantomstub/faults.h"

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
