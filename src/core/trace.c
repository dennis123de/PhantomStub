#include "phantomstub/trace.h"
#include <stddef.h>
#include <string.h>
#include <stdio.h>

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

ps_err_t ps_trace_format_jsonl(char *buffer, size_t capacity,
                               size_t *out_length) {
    size_t used = 0U;
    size_t i;
    int written;
    if (buffer == NULL || out_length == NULL || capacity == 0U) {
        return PS_ERR_INVALID_ARG;
    }
    written = snprintf(buffer + used, capacity - used,
                       "{\"version\":%u,\"events\":[",
                       PS_TRACE_FORMAT_VERSION);
    if (written < 0 || (size_t)written >= capacity - used) {
        return PS_ERR_NOMEM;
    }
    used += (size_t)written;
    for (i = 0U; i < g_trace_count; i++) {
        const char *kind = g_trace_events[i].kind;
        if (kind == NULL) {
            kind = "";
        }
        written = snprintf(buffer + used, capacity - used,
                           "%s{\"timestamp_ns\":%llu,"
                           "\"event_type\":%d,\"kind\":\"%s\","
                           "\"value\":%llu}",
                           i == 0U ? "" : ",",
                           (unsigned long long)g_trace_events[i].timestamp_ns,
                           g_trace_events[i].event_type, kind,
                           (unsigned long long)g_trace_events[i].value);
        if (written < 0 || (size_t)written >= capacity - used) {
            return PS_ERR_NOMEM;
        }
        used += (size_t)written;
    }
    written = snprintf(buffer + used, capacity - used, "]}\n");
    if (written < 0 || (size_t)written >= capacity - used) {
        return PS_ERR_NOMEM;
    }
    used += (size_t)written;
    *out_length = used;
    return PS_OK;
}

ps_err_t ps_trace_write_jsonl(const char *filename) {
    char buffer[65536];
    size_t length;
    FILE *fp;
    ps_err_t err;
    if (filename == NULL || filename[0] == '\0') {
        return PS_ERR_INVALID_ARG;
    }
    err = ps_trace_format_jsonl(buffer, sizeof(buffer), &length);
    if (err != PS_OK) {
        return err;
    }
    fp = fopen(filename, "wb");
    if (fp == NULL) {
        return PS_ERR_IO;
    }
    if (fwrite(buffer, 1U, length, fp) != length) {
        fclose(fp);
        return PS_ERR_IO;
    }
    fclose(fp);
    return PS_OK;
}
