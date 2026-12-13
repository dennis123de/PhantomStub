#include "phantomstub/resmgr.h"

#include <stddef.h>

ps_err_t ps_resmgr_init(ps_resmgr_t *mgr) {
    if (mgr == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    mgr->attached = 0;
    mgr->path = NULL;
    mgr->dispatch_running = 0;
    mgr->open_count = 0;
    return PS_OK;
}

ps_err_t ps_resmgr_start(ps_resmgr_t *mgr, const ps_device_spec_t *spec) {
    if (mgr == NULL || spec == NULL || spec->path == NULL ||
        spec->path[0] == '\0') {
        return PS_ERR_INVALID_ARG;
    }
    if (mgr->attached) {
        return PS_ERR_STATE;
    }
    mgr->attached = 1;
    mgr->path = spec->path;
    mgr->dispatch_running = 1;
    return PS_OK;
}

ps_err_t ps_resmgr_stop(ps_resmgr_t *mgr) {
    if (mgr == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    mgr->attached = 0;
    mgr->dispatch_running = 0;
    mgr->open_count = 0;
    return PS_OK;
}

ps_err_t ps_resmgr_open(ps_resmgr_t *mgr) {
    if (mgr == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    if (!mgr->attached || !mgr->dispatch_running) {
        return PS_ERR_STATE;
    }
    mgr->open_count++;
    return PS_OK;
}

ps_err_t ps_resmgr_close(ps_resmgr_t *mgr) {
    if (mgr == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    if (mgr->open_count == 0) {
        return PS_ERR_STATE;
    }
    mgr->open_count--;
    return PS_OK;
}

ps_err_t ps_resmgr_dispatch(ps_resmgr_t *mgr, int iterations) {
    if (mgr == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    if (iterations < 0) {
        return PS_ERR_INVALID_ARG;
    }
    if (!mgr->attached || !mgr->dispatch_running) {
        return PS_ERR_STATE;
    }
    return PS_OK;
}
