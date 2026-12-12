#ifndef PHANTOMSTUB_SPEC_H
#define PHANTOMSTUB_SPEC_H

#include "phantomstub/behavior.h"
#include "phantomstub/error.h"

/* Device kind: resource manager (path style /dev slash-star) or IPC
 * service (name_attach).
 */
typedef enum {
    PS_DEVICE_KIND_RESMGR,   /* QNX resource manager device */
    PS_DEVICE_KIND_IPC,      /* IPC service exposed via name_attach */
} ps_device_kind_t;

typedef struct {
    const char *path;           /* path for resmgr device, service name for IPC */
    const char *name;           /* human-readable device/service name */
    ps_device_kind_t kind;      /* resmgr device or IPC service */
    int update_rate_hz;         /* behavior update rate in Hz (0 = event-driven) */
    const char *behavior;       /* behavior data source type name */
    ps_behavior_config_t behavior_config; /* defaulted source parameters */
} ps_device_spec_t;

ps_err_t ps_spec_init(ps_device_spec_t *spec);
void ps_spec_free(ps_device_spec_t *spec);
ps_err_t ps_spec_load(const char *filename, ps_device_spec_t *spec);

#endif /* PHANTOMSTUB_SPEC_H */
