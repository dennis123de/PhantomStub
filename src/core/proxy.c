#include "phantomstub/proxy.h"

#include <string.h>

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
