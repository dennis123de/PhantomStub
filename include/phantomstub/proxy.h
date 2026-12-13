#ifndef PHANTOMSTUB_PROXY_H
#define PHANTOMSTUB_PROXY_H

#include <stddef.h>
#include <stdint.h>

#include "phantomstub/error.h"

typedef struct {
    const char *service_name;
    int active;
} ps_proxy_t;

ps_err_t ps_proxy_start(ps_proxy_t *proxy, const char *service_name);
ps_err_t ps_proxy_stop(ps_proxy_t *proxy);
ps_err_t ps_proxy_forward(ps_proxy_t *proxy, const void *request,
                          size_t request_size, void *reply,
                          size_t reply_capacity, size_t *reply_size,
                          ps_err_t (*upstream)(const void *, size_t,
                                               void *, size_t, size_t *));

#endif /* PHANTOMSTUB_PROXY_H */
