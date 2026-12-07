#ifndef PHANTOMSTUB_PROXY_H
#define PHANTOMSTUB_PROXY_H

#include "phantomstub/error.h"

typedef struct {
    const char *service_name;
    int active;
} ps_proxy_t;

ps_err_t ps_proxy_start(ps_proxy_t *proxy, const char *service_name);
ps_err_t ps_proxy_stop(ps_proxy_t *proxy);

#endif /* PHANTOMSTUB_PROXY_H */
