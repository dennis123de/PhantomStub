#ifndef PHANTOMSTUB_RESMGR_H
#define PHANTOMSTUB_RESMGR_H

#include "phantomstub/error.h"
#include "phantomstub/spec.h"

typedef struct {
    int attached;
    const char *path;
} ps_resmgr_t;

ps_err_t ps_resmgr_start(ps_resmgr_t *mgr, const ps_device_spec_t *spec);
ps_err_t ps_resmgr_stop(ps_resmgr_t *mgr);

#endif /* PHANTOMSTUB_RESMGR_H */
