#ifndef PHANTOMSTUB_DEVICE_STATE_H
#define PHANTOMSTUB_DEVICE_STATE_H

#include "phantomstub/error.h"

typedef enum {
    PS_DEVICE_STATE_INIT,
    PS_DEVICE_STATE_READY,
    PS_DEVICE_STATE_DEGRADED,
    PS_DEVICE_STATE_FAILED
} ps_device_state_t;

typedef struct {
    ps_device_state_t state;
} ps_device_state_machine_t;

typedef struct {
    int visible;
} ps_device_presence_t;

ps_err_t ps_device_state_init(ps_device_state_machine_t *machine);
ps_err_t ps_device_state_reset(ps_device_state_machine_t *machine);
ps_err_t ps_device_state_transition(ps_device_state_machine_t *machine,
                                    ps_device_state_t next_state);
ps_err_t ps_device_state_get(const ps_device_state_machine_t *machine,
                             ps_device_state_t *out_state);
const char *ps_device_state_str(ps_device_state_t state);
ps_err_t ps_device_presence_init(ps_device_presence_t *presence);
ps_err_t ps_device_presence_disappear(ps_device_presence_t *presence,
                                      ps_device_state_machine_t *machine);
ps_err_t ps_device_presence_reappear(ps_device_presence_t *presence,
                                     ps_device_state_machine_t *machine);
ps_err_t ps_device_presence_check(const ps_device_presence_t *presence);

#endif /* PHANTOMSTUB_DEVICE_STATE_H */
