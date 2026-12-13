/* QNX SDP 8.0 IPC proxy stub (name_attach / MsgSend / MsgReply).
 * Verified only by QNX Runner on QNX SDP 8.0.
 */
#include "phantomstub/proxy.h"
#include <stddef.h>

ps_err_t ps_proxy_start(ps_proxy_t *proxy, const char *service_name) {
    if (proxy == NULL || service_name == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    proxy->service_name = service_name;
    proxy->active = 0;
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
