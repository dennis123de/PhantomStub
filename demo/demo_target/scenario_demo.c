#include "demo_target.h"
#include "phantomstub/scenario.h"
#include "phantomstub/trace.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char **argv) {
    ps_scenario_t scenario;
    ps_trace_event_t events[4096];
    demo_target_t target;
    size_t count = 0U;
    size_t i;
    size_t sample_count = 0U;
    size_t out_of_range = 0U;
    size_t fault_events = 0U;
    const char *fault_name = "";
    uint64_t seed;
    FILE *report;
    int report_failed;
    ps_err_t err;

    if (argc != 4) {
        fprintf(stderr,
                "Usage: %s <scenario.json> <trace.jsonl> <report.json>\n",
                argv[0]);
        return 2;
    }
    err = ps_scenario_load(argv[1], &scenario);
    if (err != PS_OK) {
        fprintf(stderr, "Unable to load scenario: %d\n", (int)err);
        return 1;
    }
    seed = scenario.seed;
    ps_trace_reset();
    err = ps_scenario_run(&scenario);
    if (err == PS_OK) {
        err = ps_trace_write_jsonl(argv[2]);
    }
    ps_scenario_free(&scenario);
    if (err != PS_OK || ps_trace_copy(events, 4096U, &count) != PS_OK) {
        fprintf(stderr, "Scenario or trace processing failed\n");
        return 1;
    }
    if (demo_target_init(&target, 0.0, 100.0, 0.0, 500U) != 0) {
        return 1;
    }
    for (i = 0U; i < count; i++) {
        double sample;
        uint64_t elapsed_ms;
        if (events[i].event_type == PS_TRACE_EVENT_FAULT) {
            fault_events++;
            fault_name = events[i].kind == NULL ? "unknown" : events[i].kind;
            continue;
        }
        if (events[i].event_type != 1 ||
            sizeof(sample) != sizeof(events[i].value)) {
            continue;
        }
        sample_count++;
        memcpy(&sample, &events[i].value, sizeof(sample));
        if (sample < 0.0 || sample > 100.0) {
            out_of_range++;
        }
        elapsed_ms = events[i].timestamp_ns / 1000000U;
        if (demo_target_update(&target, sample, elapsed_ms) != 0) {
            fprintf(stderr, "Target rejected sample at %llu ms\n",
                    (unsigned long long)elapsed_ms);
            return 1;
        }
        printf("sample_ms=%llu value=%.3f state=%d output=%.3f\n",
               (unsigned long long)elapsed_ms, sample, (int)target.state,
               demo_target_output(&target));
    }
    printf("scenario=%s seed=%llu samples=%llu faults=%llu final_state=%d output=%.3f\n",
           argv[1], (unsigned long long)seed,
           (unsigned long long)sample_count,
           (unsigned long long)fault_events, (int)target.state,
           demo_target_output(&target));
    report = fopen(argv[3], "wb");
    if (report == NULL) {
        perror("open report");
        return 1;
    }
    report_failed = fprintf(report,
                "{\n"
                "  \"scope\": \"modeled_sensor_range\",\n"
                "  \"scenario\": \"%s\",\n"
                "  \"seed\": %llu,\n"
                "  \"samples\": %llu,\n"
                "  \"fault_events\": %llu,\n"
                "  \"fault_kind\": \"%s\",\n"
                "  \"out_of_range_samples\": %llu,\n"
                "  \"final_state\": %d\n"
                "}\n",
                argv[1], (unsigned long long)seed,
                (unsigned long long)sample_count,
                (unsigned long long)fault_events, fault_name,
                (unsigned long long)out_of_range,
                (int)target.state) < 0;
    if (fclose(report) != 0) {
        report_failed = 1;
    }
    if (report_failed) {
        fprintf(stderr, "Unable to write report\n");
        return 1;
    }
    return target.state == DEMO_STATE_DEGRADED ||
                   target.state == DEMO_STATE_FAILED
               ? 1
               : 0;
}
