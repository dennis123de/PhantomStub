#include "phantomstub/proxy.h"

#include <string.h>
#include "phantomstub/os.h"
#include "phantomstub/trace.h"

ps_err_t ps_proxy_start(ps_proxy_t *proxy, const char *service_name) {
    if (proxy == NULL || service_name == NULL || service_name[0] == '\0') {
        return PS_ERR_INVALID_ARG;
    }
    proxy->service_name = service_name;
    proxy->active = 1;
    return PS_OK;
}

ps_err_t ps_proxy_stop(ps_proxy_t *proxy) {
    if (proxy == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    proxy->active = 0;
    return PS_OK;
}

ps_err_t ps_proxy_forward(ps_proxy_t *proxy, const void *request,
                          size_t request_size, void *reply,
                          size_t reply_capacity, size_t *reply_size,
                          ps_err_t (*upstream)(const void *, size_t,
                                               void *, size_t, size_t *)) {
    ps_err_t err;
    if (proxy == NULL || !proxy->active || request == NULL ||
        reply == NULL || reply_size == NULL || upstream == NULL ||
        reply_capacity == 0U) {
        return PS_ERR_INVALID_ARG;
    }
    *reply_size = 0U;
    err = upstream(request, request_size, reply,
                   reply_capacity, reply_size);
    if (err != PS_OK) {
        return err;
    }
    if (*reply_size > reply_capacity) {
        *reply_size = 0U;
        return PS_ERR_INVALID_ARG;
    }
    return PS_OK;
}

ps_err_t ps_proxy_faults_init(ps_proxy_faults_t *faults) {
    ps_err_t err;
    if (faults == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    err = ps_fault_init(&faults->delay, PS_FAULT_DELAY);
    if (err == PS_OK) {
        err = ps_fault_init(&faults->never_reply, PS_FAULT_NEVER_REPLY);
    }
    if (err == PS_OK) {
        err = ps_fault_init(&faults->error_code, PS_FAULT_ERROR_CODE);
    }
    if (err == PS_OK) {
        err = ps_fault_init(&faults->partial_read, PS_FAULT_PARTIAL_READ);
    }
    if (err == PS_OK) {
        err = ps_fault_init(&faults->corrupt_reply,
                            PS_FAULT_CORRUPT_VALUE);
    }
    return err;
}

ps_err_t ps_proxy_forward_faulted(ps_proxy_t *proxy,
                                  const void *request, size_t request_size,
                                  void *reply, size_t reply_capacity,
                                  size_t *reply_size,
                                  ps_proxy_faults_t *faults,
                                  ps_prng_t *rng,
                                  ps_err_t (*upstream)(const void *, size_t,
                                                       void *, size_t, size_t *)) {
    ps_trace_event_t event;
    ps_err_t err;
    int reply_ok;
    uint64_t reply_at;

    if (proxy == NULL || !proxy->active || request == NULL ||
        reply == NULL || reply_size == NULL || faults == NULL ||
        upstream == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    event.timestamp_ns = ps_os_now_ns();
    event.event_type = PS_TRACE_EVENT_REQUEST;
    event.kind = "proxy_request";
    event.value = (uint64_t)request_size;
    (void)ps_trace_record(&event);

    if (faults->never_reply.active) {
        event.event_type = PS_TRACE_EVENT_FAULT;
        event.kind = "never_reply";
        (void)ps_trace_record(&event);
        return PS_ERR_TIMEOUT;
    }
    if (faults->delay.active) {
        event.event_type = PS_TRACE_EVENT_FAULT;
        event.kind = "delay";
        event.value = faults->delay.delay_ns;
        (void)ps_trace_record(&event);
        (void)ps_os_sleep_ns(faults->delay.delay_ns);
    }
    if (faults->error_code.active) {
        event.event_type = PS_TRACE_EVENT_FAULT;
        event.kind = "error_code";
        event.value = (uint64_t)faults->error_code.error_code;
        (void)ps_trace_record(&event);
        return PS_ERR_IO;
    }
    err = ps_proxy_forward(proxy, request, request_size, reply,
                           reply_capacity, reply_size, upstream);
    if (err != PS_OK) {
        return err;
    }
    if (faults->partial_read.active &&
        faults->partial_read.read_bytes < *reply_size) {
        *reply_size = faults->partial_read.read_bytes;
        event.event_type = PS_TRACE_EVENT_FAULT;
        event.kind = "partial_read";
        event.value = (uint64_t)*reply_size;
        (void)ps_trace_record(&event);
    }
    if (faults->corrupt_reply.active && rng != NULL &&
        *reply_size != 0U) {
        unsigned char *bytes = (unsigned char *)reply;
        size_t index = (size_t)(ps_prng_next_u32(rng) %
                                (uint32_t)*reply_size);
        unsigned char mask =
            (unsigned char)(1U << (ps_prng_next_u32(rng) & 7U));
        bytes[index] ^= mask;
        event.event_type = PS_TRACE_EVENT_FAULT;
        event.kind = "corrupt_value";
        event.value = (uint64_t)index;
        (void)ps_trace_record(&event);
    }
    event.timestamp_ns = ps_os_now_ns();
    event.event_type = PS_TRACE_EVENT_REPLY;
    event.kind = "proxy_reply";
    event.value = (uint64_t)*reply_size;
    (void)ps_trace_record(&event);
    (void)ps_fault_reply_schedule(&faults->delay,
                                  ps_os_now_ns(), 0U,
                                  &reply_ok, &reply_at);
    return PS_OK;
}
