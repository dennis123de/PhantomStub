#ifndef PHANTOMSTUB_TRACE_H
#define PHANTOMSTUB_TRACE_H

#include <stdint.h>
#include <stddef.h>
#include "phantomstub/error.h"

typedef struct {
    uint64_t timestamp_ns;
    int event_type;
    const char *kind;
    uint64_t value;
} ps_trace_event_t;

#define PS_TRACE_FORMAT_VERSION 1U
#define PS_TRACE_EVENT_REQUEST 1
#define PS_TRACE_EVENT_REPLY 2
#define PS_TRACE_EVENT_FAULT 3
#define PS_TRACE_EVENT_STATE 4

ps_err_t ps_trace_record(const ps_trace_event_t *ev);
void ps_trace_reset(void);
size_t ps_trace_size(void);
ps_err_t ps_trace_copy(ps_trace_event_t *events, size_t capacity,
                       size_t *out_count);
uint64_t ps_trace_hash(void);
ps_err_t ps_trace_format_jsonl(char *buffer, size_t capacity,
                               size_t *out_length);
ps_err_t ps_trace_write_jsonl(const char *filename);

#endif /* PHANTOMSTUB_TRACE_H */
