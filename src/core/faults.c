#include "phantomstub/faults.h"

const char *ps_fault_kind_name(ps_fault_kind_t kind) {
    switch (kind) {
        case PS_FAULT_NONE:         return "none";
        case PS_FAULT_DELAY:        return "delay";
        case PS_FAULT_NEVER_REPLY:  return "never_reply";
        case PS_FAULT_ERRNO:        return "errno";
        case PS_FAULT_SHORT_READ:   return "short_read";
        case PS_FAULT_STUCK_VALUE:  return "stuck_value";
        case PS_FAULT_OUT_OF_RANGE: return "out_of_range";
        case PS_FAULT_CORRUPT_VALUE:return "corrupt_value";
        case PS_FAULT_DISAPPEAR:    return "disappear";
        case PS_FAULT_PULSE_DROP:   return "pulse_drop";
        default:                    return "unknown";
    }
}
