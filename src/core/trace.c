#include "phantomstub/trace.h"
#include <stddef.h>

ps_err_t ps_trace_record(const ps_trace_event_t *ev) {
    if (ev == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    return PS_OK;
}
