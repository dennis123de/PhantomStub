#include "phantomstub/trace.h"
#include <stddef.h>
#include <string.h>

#define PS_TRACE_MAX_EVENTS 4096U

static ps_trace_event_t g_trace_events[PS_TRACE_MAX_EVENTS];
static size_t g_trace_count;

ps_err_t ps_trace_record(const ps_trace_event_t *ev) {
    if (ev == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    if (g_trace_count < PS_TRACE_MAX_EVENTS) {
        g_trace_events[g_trace_count++] = *ev;
    }
    return PS_OK;
}

void ps_trace_reset(void) {
    g_trace_count = 0U;
}

size_t ps_trace_size(void) {
    return g_trace_count;
}

ps_err_t ps_trace_copy(ps_trace_event_t *events, size_t capacity,
                       size_t *out_count) {
    if (out_count == NULL || (events == NULL && capacity != 0U)) {
        return PS_ERR_INVALID_ARG;
    }
    if (capacity < g_trace_count) {
        return PS_ERR_NOMEM;
    }
    if (g_trace_count != 0U) {
        memcpy(events, g_trace_events,
               g_trace_count * sizeof(g_trace_events[0]));
    }
    *out_count = g_trace_count;
    return PS_OK;
}

uint64_t ps_trace_hash(void) {
    uint64_t hash = 1469598103934665603ULL;
    size_t i;
    for (i = 0U; i < g_trace_count; i++) {
        unsigned char bytes[12];
        size_t byte;
        memcpy(bytes, &g_trace_events[i].timestamp_ns,
               sizeof(g_trace_events[i].timestamp_ns));
        memcpy(bytes + 8, &g_trace_events[i].event_type,
               sizeof(g_trace_events[i].event_type));
        for (byte = 0U; byte < sizeof(bytes); byte++) {
            hash ^= bytes[byte];
            hash *= 1099511628211ULL;
        }
    }
    return hash;
}
