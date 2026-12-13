#ifndef PHANTOMSTUB_RESMGR_H
#define PHANTOMSTUB_RESMGR_H

#include <stddef.h>
#include <stdint.h>

#include "phantomstub/error.h"
#include "phantomstub/spec.h"
#include "phantomstub/behavior.h"
#include "phantomstub/faults.h"
#include "phantomstub/device_state.h"

typedef struct {
    int attached;
    const char *path;
    int dispatch_running;
    int open_count;
} ps_resmgr_t;

typedef struct {
    uint64_t code;
    uint64_t payload;
} ps_resmgr_devctl_entry_t;

typedef struct {
    ps_resmgr_devctl_entry_t *entries;
    size_t entry_count;
    size_t entry_capacity;
} ps_resmgr_devctl_table_t;

ps_err_t ps_resmgr_start(ps_resmgr_t *mgr, const ps_device_spec_t *spec);
ps_err_t ps_resmgr_stop(ps_resmgr_t *mgr);
ps_err_t ps_resmgr_init(ps_resmgr_t *mgr);
ps_err_t ps_resmgr_open(ps_resmgr_t *mgr);
ps_err_t ps_resmgr_close(ps_resmgr_t *mgr);
ps_err_t ps_resmgr_dispatch(ps_resmgr_t *mgr, int iterations);
ps_err_t ps_resmgr_read(ps_resmgr_t *mgr,
                        const ps_device_presence_t *presence,
                        const ps_device_state_machine_t *state,
                        const ps_behavior_t *behavior,
                        const ps_fault_t *fault,
                        uint64_t offset_ns, void *buffer,
                        size_t capacity, size_t *out_read);
ps_err_t ps_resmgr_write(ps_resmgr_t *mgr,
                         const ps_device_presence_t *presence,
                         const ps_device_state_machine_t *state,
                         uint64_t offset_ns, const void *buffer,
                         size_t size, size_t *out_written);
ps_err_t ps_resmgr_devctl_table_init(ps_resmgr_devctl_table_t *table);
void ps_resmgr_devctl_table_free(ps_resmgr_devctl_table_t *table);
ps_err_t ps_resmgr_devctl_register(ps_resmgr_devctl_table_t *table,
                                   uint64_t code, uint64_t payload);
ps_err_t ps_resmgr_devctl_dispatch(const ps_resmgr_devctl_table_t *table,
                                   uint64_t code, uint64_t *out_payload);

#endif /* PHANTOMSTUB_RESMGR_H */
