#include "phantomstub/report.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>

ps_err_t ps_report_init(ps_report_t *rep) {
    if (rep == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    rep->total_faults = 0;
    rep->passed = 0;
    rep->catalogued_faults = 11;
    rep->exercised_faults = 0;
    rep->trigger_count = 0;
    rep->seed = 0U;
    rep->spec = NULL;
    rep->scenario = NULL;
    return PS_OK;
}

ps_err_t ps_report_write_json(const ps_report_t *rep, const char *path) {
    if (rep == NULL || path == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    FILE *fp = fopen(path, "wb");
    if (fp == NULL) {
        return PS_ERR_IO;
    }
    if (fprintf(fp,
                "{\n"
                "  \"seed\": %llu,\n"
                "  \"spec\": \"%s\",\n"
                "  \"scenario\": \"%s\",\n"
                "  \"catalogued_faults\": %d,\n"
                "  \"exercised_faults\": %d,\n"
                "  \"trigger_count\": %d,\n"
                "  \"total_faults\": %d,\n"
                "  \"passed\": %d\n"
                "}\n",
                (unsigned long long)rep->seed,
                rep->spec == NULL ? "" : rep->spec,
                rep->scenario == NULL ? "" : rep->scenario,
                rep->catalogued_faults,
                rep->exercised_faults,
                rep->trigger_count,
                rep->total_faults,
                rep->passed) < 0) {
        fclose(fp);
        return PS_ERR_IO;
    }
    fclose(fp);
    return PS_OK;
}

ps_err_t ps_report_write_text(const ps_report_t *rep, const char *path) {
    FILE *fp;
    if (rep == NULL || path == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    fp = fopen(path, "wb");
    if (fp == NULL) {
        return PS_ERR_IO;
    }
    if (fprintf(fp,
                "seed=%llu\n"
                "spec=%s\n"
                "scenario=%s\n"
                "catalogued_faults=%d\n"
                "exercised_faults=%d\n"
                "trigger_count=%d\n"
                "total_faults=%d\n"
                "passed=%d\n",
                (unsigned long long)rep->seed,
                rep->spec == NULL ? "" : rep->spec,
                rep->scenario == NULL ? "" : rep->scenario,
                rep->catalogued_faults,
                rep->exercised_faults,
                rep->trigger_count,
                rep->total_faults,
                rep->passed) < 0) {
        fclose(fp);
        return PS_ERR_IO;
    }
    fclose(fp);
    return PS_OK;
}

ps_err_t ps_report_generate(ps_report_t *rep, uint64_t seed,
                            const char *spec, const char *scenario,
                            const int *fault_exercised,
                            size_t fault_exercised_count) {
    size_t i;
    int exercised = 0;
    int triggers = 0;
    if (rep == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    rep->seed = seed;
    rep->spec = spec;
    rep->scenario = scenario;
    if (fault_exercised != NULL) {
        for (i = 0U; i < fault_exercised_count; i++) {
            if (fault_exercised[i] != 0) {
                exercised++;
                triggers++;
            }
        }
    }
    rep->exercised_faults = exercised;
    rep->trigger_count = triggers;
    rep->total_faults = exercised;
    rep->passed = exercised == (int)fault_exercised_count ? 1 : 0;
    if (fault_exercised_count == 0U) {
        rep->passed = 1;
    }
    return PS_OK;
}
