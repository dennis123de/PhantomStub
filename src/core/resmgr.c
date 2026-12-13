#include "phantomstub/resmgr.h"

#include <stddef.h>
#include <string.h>
#include <stdlib.h>

ps_err_t ps_resmgr_init(ps_resmgr_t *mgr) {
    if (mgr == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    mgr->attached = 0;
    mgr->path = NULL;
    mgr->dispatch_running = 0;
    mgr->open_count = 0;
    return PS_OK;
}

ps_err_t ps_resmgr_start(ps_resmgr_t *mgr, const ps_device_spec_t *spec) {
    if (mgr == NULL || spec == NULL || spec->path == NULL ||
        spec->path[0] == '\0') {
        return PS_ERR_INVALID_ARG;
    }
    if (mgr->attached) {
        return PS_ERR_STATE;
    }
    mgr->attached = 1;
    mgr->path = spec->path;
    mgr->dispatch_running = 1;
    return PS_OK;
}

ps_err_t ps_resmgr_stop(ps_resmgr_t *mgr) {
    if (mgr == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    mgr->attached = 0;
    mgr->dispatch_running = 0;
    mgr->open_count = 0;
    return PS_OK;
}

ps_err_t ps_resmgr_open(ps_resmgr_t *mgr) {
    if (mgr == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    if (!mgr->attached || !mgr->dispatch_running) {
        return PS_ERR_STATE;
    }
    mgr->open_count++;
    return PS_OK;
}

ps_err_t ps_resmgr_close(ps_resmgr_t *mgr) {
    if (mgr == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    if (mgr->open_count == 0) {
        return PS_ERR_STATE;
    }
    mgr->open_count--;
    return PS_OK;
}

ps_err_t ps_resmgr_dispatch(ps_resmgr_t *mgr, int iterations) {
    if (mgr == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    if (iterations < 0) {
        return PS_ERR_INVALID_ARG;
    }
    if (!mgr->attached || !mgr->dispatch_running) {
        return PS_ERR_STATE;
    }
    return PS_OK;
}

ps_err_t ps_resmgr_read(ps_resmgr_t *mgr,
                        const ps_device_presence_t *presence,
                        const ps_device_state_machine_t *state,
                        const ps_behavior_t *behavior,
                        const ps_fault_t *fault,
                        uint64_t offset_ns, void *buffer,
                        size_t capacity, size_t *out_read) {
    ps_device_state_t device_state;
    double value;
    ps_err_t err;
    size_t produced;
    if (mgr == NULL || presence == NULL || state == NULL ||
        behavior == NULL || buffer == NULL || out_read == NULL ||
        capacity == 0U) {
        return PS_ERR_INVALID_ARG;
    }
    if (!mgr->attached || !mgr->dispatch_running) {
        return PS_ERR_STATE;
    }
    err = ps_device_presence_check(presence);
    if (err != PS_OK) {
        return err;
    }
    err = ps_device_state_get(state, &device_state);
    if (err != PS_OK) {
        return err;
    }
    if (device_state != PS_DEVICE_STATE_READY &&
        device_state != PS_DEVICE_STATE_DEGRADED) {
        return PS_ERR_STATE;
    }
    err = ps_behavior_sample(behavior,
                             (double)offset_ns / 1000000000.0,
                             &value);
    if (err != PS_OK) {
        return err;
    }
    if (fault != NULL && fault->active &&
        fault->kind == PS_FAULT_CORRUPT_VALUE) {
        uint64_t bits;
        ps_prng_t rng;
        ps_prng_seed(&rng, 1U);
        memcpy(&bits, &value, sizeof(bits));
        bits ^= 1ULL;
        memcpy(&value, &bits, sizeof(value));
    }
    produced = sizeof(value);
    if (capacity < produced) {
        produced = capacity;
    }
    if (fault != NULL && fault->active &&
        fault->kind == PS_FAULT_PARTIAL_READ &&
        fault->read_bytes < produced) {
        produced = fault->read_bytes;
    }
    memcpy(buffer, &value, produced);
    *out_read = produced;
    return PS_OK;
}

ps_err_t ps_resmgr_write(ps_resmgr_t *mgr,
                         const ps_device_presence_t *presence,
                         const ps_device_state_machine_t *state,
                         uint64_t offset_ns, const void *buffer,
                         size_t size, size_t *out_written) {
    ps_device_state_t device_state;
    ps_err_t err;
    (void)offset_ns;
    if (mgr == NULL || presence == NULL || state == NULL ||
        buffer == NULL || out_written == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    if (!mgr->attached || !mgr->dispatch_running) {
        return PS_ERR_STATE;
    }
    err = ps_device_presence_check(presence);
    if (err != PS_OK) {
        return err;
    }
    err = ps_device_state_get(state, &device_state);
    if (err != PS_OK) {
        return err;
    }
    if (device_state == PS_DEVICE_STATE_FAILED) {
        return PS_ERR_STATE;
    }
    *out_written = size;
    return PS_OK;
}

ps_err_t ps_resmgr_devctl_table_init(ps_resmgr_devctl_table_t *table) {
    if (table == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    table->entries = NULL;
    table->entry_count = 0U;
    table->entry_capacity = 0U;
    return PS_OK;
}

void ps_resmgr_devctl_table_free(ps_resmgr_devctl_table_t *table) {
    if (table == NULL) {
        return;
    }
    free(table->entries);
    table->entries = NULL;
    table->entry_count = 0U;
    table->entry_capacity = 0U;
}

ps_err_t ps_resmgr_devctl_register(ps_resmgr_devctl_table_t *table,
                                   uint64_t code, uint64_t payload) {
    ps_resmgr_devctl_entry_t *entries;
    size_t capacity;
    size_t i;
    if (table == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    for (i = 0U; i < table->entry_count; i++) {
        if (table->entries[i].code == code) {
            table->entries[i].payload = payload;
            return PS_OK;
        }
    }
    if (table->entry_count == table->entry_capacity) {
        capacity = table->entry_capacity == 0U
                       ? 4U
                       : table->entry_capacity * 2U;
        if (capacity < table->entry_capacity ||
            capacity > SIZE_MAX / sizeof(*entries)) {
            return PS_ERR_NOMEM;
        }
        entries = (ps_resmgr_devctl_entry_t *)realloc(
            table->entries, capacity * sizeof(*entries));
        if (entries == NULL) {
            return PS_ERR_NOMEM;
        }
        table->entries = entries;
        table->entry_capacity = capacity;
    }
    table->entries[table->entry_count].code = code;
    table->entries[table->entry_count].payload = payload;
    table->entry_count++;
    return PS_OK;
}

ps_err_t ps_resmgr_devctl_dispatch(const ps_resmgr_devctl_table_t *table,
                                   uint64_t code, uint64_t *out_payload) {
    size_t i;
    if (table == NULL || out_payload == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    for (i = 0U; i < table->entry_count; i++) {
        if (table->entries[i].code == code) {
            *out_payload = table->entries[i].payload;
            return PS_OK;
        }
    }
    return PS_ERR_NOT_FOUND;
}
