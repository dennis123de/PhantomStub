#ifndef PHANTOMSTUB_REPORT_H
#define PHANTOMSTUB_REPORT_H

#include "phantomstub/error.h"

typedef struct {
    int total_faults;
    int passed;
} ps_report_t;

ps_err_t ps_report_init(ps_report_t *rep);
ps_err_t ps_report_write_json(const ps_report_t *rep, const char *path);

#endif /* PHANTOMSTUB_REPORT_H */
