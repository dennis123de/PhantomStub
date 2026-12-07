#ifndef PHANTOMSTUB_FAULTS_H
#define PHANTOMSTUB_FAULTS_H

#include "phantomstub/error.h"

typedef enum {
    PS_FAULT_NONE = 0,
    PS_FAULT_DELAY,
    PS_FAULT_NEVER_REPLY,
    PS_FAULT_ERRNO,
    PS_FAULT_SHORT_READ,
    PS_FAULT_STUCK_VALUE,
    PS_FAULT_OUT_OF_RANGE,
    PS_FAULT_CORRUPT_VALUE,
    PS_FAULT_DISAPPEAR,
    PS_FAULT_PULSE_DROP
} ps_fault_kind_t;

typedef struct {
    ps_fault_kind_t kind;
    int active;
} ps_fault_t;

const char *ps_fault_kind_name(ps_fault_kind_t kind);

#endif /* PHANTOMSTUB_FAULTS_H */
