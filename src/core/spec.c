#include "phantomstub/spec.h"
#include <stddef.h>

ps_err_t ps_spec_init(ps_device_spec_t *spec) {
    if (spec == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    spec->path = NULL;
    spec->name = NULL;
    spec->kind = PS_DEVICE_KIND_RESMGR;
    spec->update_rate_hz = 0;
    spec->behavior = NULL;
    return PS_OK;
}

void ps_spec_free(ps_device_spec_t *spec) {
    if (spec == NULL) {
        return;
    }
    spec->path = NULL;
    spec->name = NULL;
    spec->kind = PS_DEVICE_KIND_RESMGR;
    spec->update_rate_hz = 0;
    spec->behavior = NULL;
}
