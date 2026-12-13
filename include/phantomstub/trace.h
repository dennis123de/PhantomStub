#ifndef PHANTOMSTUB_TRACE_H
#define PHANTOMSTUB_TRACE_H

#include <stdint.h>
#include <stddef.h>
#include "phantomstub/error.h"

typedef struct {
    uint64_t timestamp_ns;
    int event_type;
} ps_trace_event_t;

ps_err_t ps_trace_record(const ps_trace_event_t *ev);
void ps_trace_reset(void);
size_t ps_trace_size(void);
ps_err_t ps_trace_copy(ps_trace_event_t *events, size_t capacity,
                       size_t *out_count);
uint64_t ps_trace_hash(void);

#endif /* PHANTOMSTUB_TRACE_H */
