#include "phantomstub/device_state.h"

#include "phantomstub/log.h"

#include <stddef.h>

static int is_valid_state(ps_device_state_t state) {
    switch (state) {
        case PS_DEVICE_STATE_INIT:
        case PS_DEVICE_STATE_READY:
        case PS_DEVICE_STATE_DEGRADED:
        case PS_DEVICE_STATE_FAILED:
            return 1;
        default:
            return 0;
    }
}

static int is_transition_allowed(ps_device_state_t from,
                                 ps_device_state_t to) {
    if (from == to) {
        return 1;
    }

    switch (from) {
        case PS_DEVICE_STATE_INIT:
            return to == PS_DEVICE_STATE_READY ||
                   to == PS_DEVICE_STATE_FAILED;
        case PS_DEVICE_STATE_READY:
            return to == PS_DEVICE_STATE_DEGRADED ||
                   to == PS_DEVICE_STATE_FAILED;
        case PS_DEVICE_STATE_DEGRADED:
            return to == PS_DEVICE_STATE_READY ||
                   to == PS_DEVICE_STATE_FAILED;
        case PS_DEVICE_STATE_FAILED:
            return to == PS_DEVICE_STATE_INIT;
        default:
            return 0;
    }
}

const char *ps_device_state_str(ps_device_state_t state) {
    switch (state) {
        case PS_DEVICE_STATE_INIT:     return "init";
        case PS_DEVICE_STATE_READY:    return "ready";
        case PS_DEVICE_STATE_DEGRADED: return "degraded";
        case PS_DEVICE_STATE_FAILED:   return "failed";
        default:                       return "unknown";
    }
}

ps_err_t ps_device_state_init(ps_device_state_machine_t *machine) {
    if (machine == NULL) {
        PS_LOG_E("cannot initialize a null device state machine");
        return PS_ERR_INVALID_ARG;
    }

    machine->state = PS_DEVICE_STATE_INIT;
    PS_LOG_I("device state initialized: %s",
             ps_device_state_str(machine->state));
    return PS_OK;
}

ps_err_t ps_device_state_reset(ps_device_state_machine_t *machine) {
    return ps_device_state_transition(machine, PS_DEVICE_STATE_INIT);
}

ps_err_t ps_device_state_transition(ps_device_state_machine_t *machine,
                                    ps_device_state_t next_state) {
    if (machine == NULL) {
        PS_LOG_E("cannot transition a null device state machine");
        return PS_ERR_INVALID_ARG;
    }
    if (!is_valid_state(next_state)) {
        PS_LOG_E("invalid target device state: %d", (int)next_state);
        return PS_ERR_INVALID_ARG;
    }
    if (!is_valid_state(machine->state)) {
        PS_LOG_E("device state machine has invalid current state: %d",
                 (int)machine->state);
        return PS_ERR_STATE;
    }
    if (!is_transition_allowed(machine->state, next_state)) {
        PS_LOG_W("disallowed device state transition: %s -> %s",
                 ps_device_state_str(machine->state),
                 ps_device_state_str(next_state));
        return PS_ERR_STATE;
    }
    if (machine->state == next_state) {
        PS_LOG_D("device state unchanged: %s",
                 ps_device_state_str(machine->state));
        return PS_OK;
    }

    PS_LOG_I("device state transition: %s -> %s",
             ps_device_state_str(machine->state),
             ps_device_state_str(next_state));
    machine->state = next_state;
    return PS_OK;
}

ps_err_t ps_device_state_get(const ps_device_state_machine_t *machine,
                             ps_device_state_t *out_state) {
    if (machine == NULL || out_state == NULL) {
        PS_LOG_E("cannot query a null device state machine or output");
        return PS_ERR_INVALID_ARG;
    }
    if (!is_valid_state(machine->state)) {
        PS_LOG_E("device state machine has invalid current state: %d",
                 (int)machine->state);
        return PS_ERR_STATE;
    }

    *out_state = machine->state;
    return PS_OK;
}

ps_err_t ps_device_presence_init(ps_device_presence_t *presence) {
    if (presence == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    presence->visible = 1;
    return PS_OK;
}

ps_err_t ps_device_presence_disappear(ps_device_presence_t *presence,
                                      ps_device_state_machine_t *machine) {
    ps_device_state_t state;
    ps_err_t err;
    if (presence == NULL || machine == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    err = ps_device_state_get(machine, &state);
    if (err != PS_OK) {
        return err;
    }
    presence->visible = 0;
    if (state == PS_DEVICE_STATE_FAILED) {
        return PS_OK;
    }
    if (state == PS_DEVICE_STATE_INIT) {
        return ps_device_state_transition(machine, PS_DEVICE_STATE_FAILED);
    }
    if (state == PS_DEVICE_STATE_READY ||
        state == PS_DEVICE_STATE_DEGRADED) {
        return ps_device_state_transition(machine, PS_DEVICE_STATE_FAILED);
    }
    return PS_ERR_STATE;
}

ps_err_t ps_device_presence_reappear(ps_device_presence_t *presence,
                                     ps_device_state_machine_t *machine) {
    ps_device_state_t state;
    ps_err_t err;
    if (presence == NULL || machine == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    err = ps_device_state_get(machine, &state);
    if (err != PS_OK) {
        return err;
    }
    presence->visible = 1;
    if (state == PS_DEVICE_STATE_FAILED) {
        err = ps_device_state_transition(machine, PS_DEVICE_STATE_INIT);
        if (err != PS_OK) {
            return err;
        }
        state = PS_DEVICE_STATE_INIT;
    }
    if (state == PS_DEVICE_STATE_INIT) {
        err = ps_device_state_transition(machine, PS_DEVICE_STATE_READY);
        if (err != PS_OK) {
            return err;
        }
    }
    return PS_OK;
}

ps_err_t ps_device_presence_check(const ps_device_presence_t *presence) {
    if (presence == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    return presence->visible ? PS_OK : PS_ERR_NOT_FOUND;
}
