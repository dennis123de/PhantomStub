#ifndef PHANTOMSTUB_REPORT_H
#define PHANTOMSTUB_REPORT_H

#include <stdint.h>
#include <stddef.h>

#include "phantomstub/error.h"

typedef struct {
    int total_faults;
    int passed;
    int catalogued_faults;
    int exercised_faults;
    int trigger_count;
    uint64_t seed;
    const char *spec;
    const char *scenario;
} ps_report_t;

ps_err_t ps_report_init(ps_report_t *rep);
ps_err_t ps_report_write_json(const ps_report_t *rep, const char *path);
ps_err_t ps_report_write_text(const ps_report_t *rep, const char *path);
ps_err_t ps_report_generate(ps_report_t *rep, uint64_t seed,
                            const char *spec, const char *scenario,
                            const int *fault_exercised,
                            size_t fault_exercised_count);

#endif /* PHANTOMSTUB_REPORT_H */
