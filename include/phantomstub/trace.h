#ifndef PHANTOMSTUB_TRACE_H
#define PHANTOMSTUB_TRACE_H

#include <stdint.h>
#include "phantomstub/error.h"

typedef struct {
    uint64_t timestamp_ns;
    int event_type;
} ps_trace_event_t;

ps_err_t ps_trace_record(const ps_trace_event_t *ev);

#endif /* PHANTOMSTUB_TRACE_H */
