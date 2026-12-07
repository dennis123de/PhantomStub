#ifndef PHANTOMSTUB_SPEC_H
#define PHANTOMSTUB_SPEC_H

#include "phantomstub/error.h"

typedef struct {
    const char *path;
    const char *name;
    int update_rate_hz;
} ps_device_spec_t;

ps_err_t ps_spec_init(ps_device_spec_t *spec);
void ps_spec_free(ps_device_spec_t *spec);

#endif /* PHANTOMSTUB_SPEC_H */
