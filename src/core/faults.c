#include "phantomstub/faults.h"
#include <stddef.h>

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
    return PS_OK;
}

const char *ps_fault_kind_name(ps_fault_kind_t kind) {
    switch (kind) {
        case PS_FAULT_NONE:         return "none";
        case PS_FAULT_DELAY:        return "delay";
        case PS_FAULT_NEVER_REPLY:  return "never_reply";
        case PS_FAULT_ERROR_CODE:   return "error_code";
        case PS_FAULT_PARTIAL_READ: return "partial_read";
        case PS_FAULT_STUCK_VALUE:  return "stuck_value";
        case PS_FAULT_OUT_OF_RANGE: return "out_of_range";
        case PS_FAULT_CORRUPT_VALUE:return "corrupt_value";
        case PS_FAULT_DISAPPEAR:    return "disappear";
        case PS_FAULT_REAPPEAR:     return "reappear";
        case PS_FAULT_PULSE_DROP:   return "pulse_drop";
        case PS_FAULT_EVENT_DROP:   return "event_drop";
        default:                    return "unknown";
    }
}
