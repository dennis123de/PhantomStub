#include "phantomstub/report.h"
#include <stddef.h>

ps_err_t ps_report_init(ps_report_t *rep) {
    if (rep == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    rep->total_faults = 0;
    rep->passed = 0;
    return PS_OK;
}

ps_err_t ps_report_write_json(const ps_report_t *rep, const char *path) {
    if (rep == NULL || path == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    return PS_OK;
}
