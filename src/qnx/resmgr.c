/* QNX SDP 8.0 resource manager stub (resmgr_attach / iofunc / devctl).
 * Verified only by QNX Runner on QNX SDP 8.0.
 */
#include "phantomstub/resmgr.h"
#include <stddef.h>

ps_err_t ps_resmgr_start(ps_resmgr_t *mgr, const ps_device_spec_t *spec) {
    if (mgr == NULL || spec == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    mgr->attached = 0;
    mgr->path = spec->path;
    return PS_ERR_UNSUPPORTED;
}

ps_err_t ps_resmgr_stop(ps_resmgr_t *mgr) {
    if (mgr == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    mgr->attached = 0;
    return PS_OK;
}
