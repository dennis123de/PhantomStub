#ifndef PHANTOMSTUB_RESMGR_H
#define PHANTOMSTUB_RESMGR_H

#include "phantomstub/error.h"
#include "phantomstub/spec.h"

typedef struct {
    int attached;
    const char *path;
    int dispatch_running;
    int open_count;
} ps_resmgr_t;

ps_err_t ps_resmgr_start(ps_resmgr_t *mgr, const ps_device_spec_t *spec);
ps_err_t ps_resmgr_stop(ps_resmgr_t *mgr);
ps_err_t ps_resmgr_init(ps_resmgr_t *mgr);
ps_err_t ps_resmgr_open(ps_resmgr_t *mgr);
ps_err_t ps_resmgr_close(ps_resmgr_t *mgr);
ps_err_t ps_resmgr_dispatch(ps_resmgr_t *mgr, int iterations);

#endif /* PHANTOMSTUB_RESMGR_H */
