#include "phantomstub/resmgr.h"
#include "phantomstub/proxy.h"
#include <stddef.h>

ps_err_t ps_resmgr_start(ps_resmgr_t *mgr, const ps_device_spec_t *spec) {
    if (mgr == NULL || spec == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    mgr->attached = 1;
    mgr->path = spec->path;
    return PS_OK;
}

ps_err_t ps_resmgr_stop(ps_resmgr_t *mgr) {
    if (mgr == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    mgr->attached = 0;
    return PS_OK;
}

ps_err_t ps_proxy_start(ps_proxy_t *proxy, const char *service_name) {
    if (proxy == NULL || service_name == NULL) {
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
