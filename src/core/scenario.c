#include "phantomstub/scenario.h"
#include "cJSON.h"
#include "phantomstub/behavior.h"
#include "phantomstub/device_state.h"
#include "phantomstub/spec.h"
#include "phantomstub/trace.h"
#include "phantomstub/os.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>

static int json_number_u64(const cJSON *item, uint64_t *out) {
    double value;
    if (item == NULL || out == NULL || !cJSON_IsNumber(item)) {
        return 0;
    }
    value = cJSON_GetNumberValue(item);
    if (!isfinite(value) || value < 0.0 ||
        value > 18446744073709551615.0) {
        return 0;
    }
    *out = (uint64_t)value;
    return 1;
}

static int json_number_double(const cJSON *item, double *out) {
    double value;
    if (item == NULL || out == NULL || !cJSON_IsNumber(item)) {
        return 0;
    }
    value = cJSON_GetNumberValue(item);
    if (!isfinite(value)) {
        return 0;
    }
    *out = value;
    return 1;
}

static ps_err_t parse_fault_event(const cJSON *event,
                                 ps_fault_t *fault) {
    const cJSON *action;
    const cJSON *item;
    const char *name;
    ps_fault_kind_t kind;
    uint64_t start_ns;
    size_t i;

    action = cJSON_GetObjectItemCaseSensitive(event, "action");
    if (!cJSON_IsString(action) || cJSON_GetStringValue(action) == NULL) {
        return PS_ERR_PARSE;
    }
    name = cJSON_GetStringValue(action);
    for (i = 1U; i <= (size_t)PS_FAULT_EVENT_DROP; i++) {
        if (strcmp(name, ps_fault_kind_name((ps_fault_kind_t)i)) == 0) {
            break;
        }
    }
    if (i > (size_t)PS_FAULT_EVENT_DROP) {
        return PS_ERR_PARSE;
    }
    kind = (ps_fault_kind_t)i;
    if (kind != PS_FAULT_STUCK_VALUE &&
        kind != PS_FAULT_OUT_OF_RANGE &&
        kind != PS_FAULT_CORRUPT_VALUE) {
        return PS_ERR_UNSUPPORTED;
    }
    if (ps_fault_init(fault, kind) != PS_OK) {
        return PS_ERR_PARSE;
    }
    item = cJSON_GetObjectItemCaseSensitive(event, "at_ns");
    if (item == NULL) {
        item = cJSON_GetObjectItemCaseSensitive(event, "time_ns");
    }
    if (!json_number_u64(item, &start_ns)) {
        return PS_ERR_PARSE;
    }
    fault->start_ns = start_ns;
    item = cJSON_GetObjectItemCaseSensitive(event, "duration_ns");
    if (item != NULL && !json_number_u64(item, &fault->duration_ns)) {
        return PS_ERR_PARSE;
    }
    item = cJSON_GetObjectItemCaseSensitive(event, "stuck_value");
    if (item != NULL && !json_number_double(item, &fault->stuck_value)) {
        return PS_ERR_PARSE;
    }
    item = cJSON_GetObjectItemCaseSensitive(event, "minimum_value");
    if (item != NULL && !json_number_double(item, &fault->minimum_value)) {
        return PS_ERR_PARSE;
    }
    item = cJSON_GetObjectItemCaseSensitive(event, "maximum_value");
    if (item != NULL && !json_number_double(item, &fault->maximum_value)) {
        return PS_ERR_PARSE;
    }
    item = cJSON_GetObjectItemCaseSensitive(event, "corruption_probability");
    if (item != NULL &&
        !json_number_double(item, &fault->corruption_probability)) {
        return PS_ERR_PARSE;
    }
    return PS_OK;
}

ps_err_t ps_scenario_init(ps_scenario_t *sc, uint64_t seed) {
    if (sc == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    sc->seed = seed;
    sc->name = NULL;
    sc->faults = NULL;
    sc->fault_count = 0U;
    sc->device_ref = NULL;
    sc->duration_ns = 0U;
    sc->step_ns = 0U;
    return PS_OK;
}

ps_err_t ps_scenario_run(ps_scenario_t *sc) {
    ps_device_spec_t spec;
    ps_behavior_t behavior;
    ps_device_state_machine_t state;
    ps_behavior_timer_t timer;
    ps_behavior_kind_t kind;
    ps_prng_t rng;
    ps_trace_event_t trace;
    uint64_t now;
    double value;
    int updated;
    ps_err_t err;

    if (sc == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    if (sc->device_ref == NULL || sc->device_ref[0] == '\0' ||
        sc->duration_ns == 0U || sc->step_ns == 0U) {
        return PS_ERR_INVALID_ARG;
    }
    err = ps_spec_load(sc->device_ref, &spec);
    if (err != PS_OK) {
        return err;
    }
    ps_prng_seed(&rng, sc->seed);
    {
        size_t fault_index;
        for (fault_index = 0U; fault_index < sc->fault_count; fault_index++) {
            sc->faults[fault_index].active = 0;
            sc->faults[fault_index].has_last_value = 0;
        }
    }
    if (spec.behavior == NULL) {
        kind = PS_BEHAVIOR_CONSTANT;
    } else {
        err = ps_behavior_kind_parse(spec.behavior, &kind);
        if (err != PS_OK) {
            ps_spec_free(&spec);
            return err;
        }
    }
    err = ps_behavior_init_config(&behavior, kind,
                                  &spec.behavior_config);
    if (err != PS_OK) {
        ps_spec_free(&spec);
        return err;
    }
    err = ps_device_state_init(&state);
    if (err == PS_OK) {
        err = ps_device_state_transition(&state, PS_DEVICE_STATE_READY);
    }
    if (err != PS_OK) {
        ps_behavior_free(&behavior);
        ps_spec_free(&spec);
        return err;
    }
#ifdef PHANTOMSTUB_HOST
    ps_os_mock_set_now_ns(0U);
#endif
    err = ps_behavior_timer_init(&timer, &behavior, &state,
                                 spec.update_rate_hz == 0
                                     ? 1U
                                     : (uint32_t)spec.update_rate_hz);
    if (err != PS_OK) {
        ps_behavior_free(&behavior);
        ps_spec_free(&spec);
        return err;
    }

    now = 0U;
    while (now <= sc->duration_ns) {
        err = ps_behavior_timer_update(&timer, &value, &updated);
        if (err != PS_OK) {
            break;
        }
        if (updated) {
            size_t fault_index;
            for (fault_index = 0U; fault_index < sc->fault_count;
                 fault_index++) {
                ps_fault_t *fault = &sc->faults[fault_index];
                int active = now >= fault->start_ns &&
                             (fault->duration_ns == 0U ||
                              now - fault->start_ns < fault->duration_ns);
                if (active && !fault->active) {
                    ps_trace_event_t fault_event;
                    fault_event.timestamp_ns = now;
                    fault_event.event_type = PS_TRACE_EVENT_FAULT;
                    fault_event.kind = ps_fault_kind_name(fault->kind);
                    fault_event.value = (uint64_t)fault->kind;
                    err = ps_trace_record(&fault_event);
                    if (err != PS_OK) {
                        break;
                    }
                }
                fault->active = active;
                if (active) {
                    double faulted_value;
                    err = ps_fault_apply_value(fault, value, &rng,
                                               &faulted_value);
                    if (err != PS_OK) {
                        break;
                    }
                    value = faulted_value;
                }
            }
            if (err != PS_OK) {
                break;
            }
            trace.timestamp_ns = now;
            trace.event_type = 1;
            trace.kind = "sample";
            trace.value = 0U;
            if (sizeof(value) == sizeof(trace.value)) {
                memcpy(&trace.value, &value, sizeof(trace.value));
            }
            err = ps_trace_record(&trace);
            if (err != PS_OK) {
                break;
            }
        }
        if (sc->duration_ns - now < sc->step_ns) {
            break;
        }
        now += sc->step_ns;
#ifdef PHANTOMSTUB_HOST
        ps_os_mock_set_now_ns(now);
#endif
    }
    ps_behavior_free(&behavior);
    ps_spec_free(&spec);
    return err;
}

static ps_err_t copy_scenario_string(const cJSON *item, const char **out) {
    char *copy;
    size_t len;
    if (!cJSON_IsString(item) || cJSON_GetStringValue(item) == NULL ||
        cJSON_GetStringValue(item)[0] == '\0') {
        return PS_ERR_PARSE;
    }
    len = strlen(cJSON_GetStringValue(item)) + 1;
    copy = (char *)malloc(len);
    if (copy == NULL) {
        return PS_ERR_NOMEM;
    }
    memcpy(copy, cJSON_GetStringValue(item), len);
    *out = copy;
    return PS_OK;
}

ps_err_t ps_scenario_load(const char *filename, ps_scenario_t *sc) {
    FILE *fp;
    long length;
    size_t read_len;
    char *buffer;
    cJSON *root;
    cJSON *item;
    ps_err_t err;
    double number;

    if (filename == NULL || sc == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    err = ps_scenario_init(sc, 0U);
    if (err != PS_OK) {
        return err;
    }
    fp = fopen(filename, "rb");
    if (fp == NULL) {
        return PS_ERR_IO;
    }
    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return PS_ERR_IO;
    }
    length = ftell(fp);
    if (length < 0 || fseek(fp, 0, SEEK_SET) != 0) {
        fclose(fp);
        return PS_ERR_IO;
    }
    buffer = (char *)malloc((size_t)length + 1);
    if (buffer == NULL) {
        fclose(fp);
        return PS_ERR_NOMEM;
    }
    read_len = fread(buffer, 1, (size_t)length, fp);
    fclose(fp);
    if (read_len != (size_t)length) {
        free(buffer);
        return PS_ERR_IO;
    }
    buffer[length] = '\0';
    root = cJSON_Parse(buffer);
    free(buffer);
    if (root == NULL) {
        return PS_ERR_PARSE;
    }
    if (!cJSON_IsObject(root)) {
        cJSON_Delete(root);
        return PS_ERR_PARSE;
    }

    item = cJSON_GetObjectItemCaseSensitive(root, "seed");
    if (item == NULL || !cJSON_IsNumber(item)) {
        cJSON_Delete(root);
        return PS_ERR_PARSE;
    }
    number = cJSON_GetNumberValue(item);
    if (!isfinite(number) || number < 0.0 ||
        number > 18446744073709551615.0) {
        cJSON_Delete(root);
        return PS_ERR_PARSE;
    }
    sc->seed = (uint64_t)number;

    item = cJSON_GetObjectItemCaseSensitive(root, "name");
    if (item != NULL) {
        err = copy_scenario_string(item, &sc->name);
        if (err != PS_OK) {
            cJSON_Delete(root);
            return err;
        }
    }
    item = cJSON_GetObjectItemCaseSensitive(root, "device");
    if (item == NULL) {
        item = cJSON_GetObjectItemCaseSensitive(root, "device_ref");
    }
    if (item == NULL) {
        cJSON_Delete(root);
        return PS_ERR_SPEC_MISSING_FIELD;
    }
    err = copy_scenario_string(item, &sc->device_ref);
    if (err != PS_OK) {
        cJSON_Delete(root);
        return err;
    }

    item = cJSON_GetObjectItemCaseSensitive(root, "duration_ns");
    if (item == NULL || !cJSON_IsNumber(item)) {
        cJSON_Delete(root);
        return PS_ERR_PARSE;
    }
    number = cJSON_GetNumberValue(item);
    if (!isfinite(number) || number < 0.0 ||
        number > 18446744073709551615.0) {
        cJSON_Delete(root);
        return PS_ERR_PARSE;
    }
    sc->duration_ns = (uint64_t)number;

    item = cJSON_GetObjectItemCaseSensitive(root, "step_ns");
    if (item == NULL) {
        sc->step_ns = 1000000U;
    } else {
        if (!cJSON_IsNumber(item)) {
            cJSON_Delete(root);
            return PS_ERR_PARSE;
        }
        number = cJSON_GetNumberValue(item);
        if (!isfinite(number) || number <= 0.0 ||
            number > 18446744073709551615.0) {
            cJSON_Delete(root);
            return PS_ERR_PARSE;
        }
        sc->step_ns = (uint64_t)number;
    }
    if (sc->duration_ns != 0U &&
        sc->step_ns > sc->duration_ns) {
        cJSON_Delete(root);
        return PS_ERR_PARSE;
    }

    item = cJSON_GetObjectItemCaseSensitive(root, "timeline");
    if (item == NULL) {
        item = cJSON_GetObjectItemCaseSensitive(root, "faults");
    }
    if (item != NULL && !cJSON_IsArray(item)) {
        cJSON_Delete(root);
        return PS_ERR_PARSE;
    }
    if (item != NULL) {
        cJSON *event;
        size_t fault_count = 0U;
        cJSON_ArrayForEach(event, item) {
            cJSON *time_item;
            cJSON *kind_item;
            cJSON *action_item;
            if (!cJSON_IsObject(event)) {
                cJSON_Delete(root);
                return PS_ERR_PARSE;
            }
            time_item = cJSON_GetObjectItemCaseSensitive(event, "at_ns");
            if (time_item == NULL) {
                time_item = cJSON_GetObjectItemCaseSensitive(event, "time_ns");
            }
            if (time_item == NULL || !cJSON_IsNumber(time_item) ||
                cJSON_GetNumberValue(time_item) < 0.0 ||
                cJSON_GetNumberValue(time_item) >
                    18446744073709551615.0) {
                cJSON_Delete(root);
                return PS_ERR_PARSE;
            }
            kind_item = cJSON_GetObjectItemCaseSensitive(event, "kind");
            action_item = cJSON_GetObjectItemCaseSensitive(event, "action");
            if (kind_item == NULL) {
                kind_item = action_item;
            }
            if (!cJSON_IsString(kind_item) ||
                cJSON_GetStringValue(kind_item) == NULL ||
                cJSON_GetStringValue(kind_item)[0] == '\0') {
                cJSON_Delete(root);
                return PS_ERR_PARSE;
            }
            if (strcmp(cJSON_GetStringValue(kind_item), "fault") == 0) {
                fault_count++;
            }
        }
        if (fault_count != 0U) {
            size_t index = 0U;
            sc->faults = (ps_fault_t *)calloc(fault_count,
                                               sizeof(*sc->faults));
            if (sc->faults == NULL) {
                cJSON_Delete(root);
                return PS_ERR_NOMEM;
            }
            cJSON_ArrayForEach(event, item) {
                cJSON *kind_item = cJSON_GetObjectItemCaseSensitive(
                    event, "kind");
                if (kind_item != NULL && cJSON_IsString(kind_item) &&
                    strcmp(cJSON_GetStringValue(kind_item), "fault") == 0) {
                    err = parse_fault_event(event, &sc->faults[index]);
                    if (err != PS_OK) {
                        sc->fault_count = index;
                        cJSON_Delete(root);
                        return err;
                    }
                    index++;
                    sc->fault_count = index;
                }
            }
        }
    }
    cJSON_Delete(root);
    return PS_OK;
}

void ps_scenario_free(ps_scenario_t *sc) {
    if (sc == NULL) {
        return;
    }
    free((void *)sc->faults);
    free((void *)sc->name);
    free((void *)sc->device_ref);
    sc->faults = NULL;
    sc->fault_count = 0U;
    sc->name = NULL;
    sc->device_ref = NULL;
    sc->seed = 0U;
    sc->duration_ns = 0U;
    sc->step_ns = 0U;
}

ps_outcome_t ps_scenario_outcome_classify(
    ps_device_state_t state, int crashed, int hung,
    int watchdog_fired) {
    if (crashed) {
        return PS_OUTCOME_CRASHED;
    }
    if (watchdog_fired) {
        return PS_OUTCOME_WATCHDOG_FIRED;
    }
    if (hung) {
        return PS_OUTCOME_HUNG;
    }
    if (state == PS_DEVICE_STATE_DEGRADED) {
        return PS_OUTCOME_DEGRADED;
    }
    return PS_OUTCOME_RECOVERED;
}

ps_err_t ps_scenario_observe(ps_scenario_observation_t *observation,
                             ps_device_state_t final_state,
                             double last_value, int value_valid,
                             size_t trace_count, int fault_observed) {
    ps_outcome_t outcome;
    if (observation == NULL || !isfinite(last_value)) {
        return PS_ERR_INVALID_ARG;
    }
    outcome = ps_scenario_outcome_classify(final_state,
                                           final_state == PS_DEVICE_STATE_FAILED,
                                           0, 0);
    observation->outcome = outcome;
    observation->final_state = final_state;
    observation->last_value = last_value;
    observation->value_valid = value_valid;
    observation->trace_count = trace_count;
    observation->fault_observed = fault_observed;
    return PS_OK;
}

ps_err_t ps_scenario_verify(const ps_scenario_observation_t *observation,
                            const ps_scenario_expectation_t *expectation) {
    if (observation == NULL || expectation == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    if (expectation->state_enabled &&
        observation->final_state != expectation->state) {
        return PS_ERR_STATE;
    }
    if (expectation->value_bounds_enabled &&
        (!observation->value_valid ||
         observation->last_value < expectation->minimum ||
         observation->last_value > expectation->maximum)) {
        return PS_ERR_PARSE;
    }
    if (expectation->require_fault &&
        !observation->fault_observed) {
        return PS_ERR_NOT_FOUND;
    }
    if (expectation->require_watchdog &&
        observation->outcome != PS_OUTCOME_WATCHDOG_FIRED) {
        return PS_ERR_TIMEOUT;
    }
    return PS_OK;
}

ps_err_t ps_scenario_suite_run(const char **paths, size_t count,
                               const char *summary_path,
                               size_t *out_passed, size_t *out_failed) {
    FILE *summary = NULL;
    size_t passed = 0U;
    size_t failed = 0U;
    size_t i;

    if (paths == NULL || out_passed == NULL || out_failed == NULL ||
        count == 0U) {
        return PS_ERR_INVALID_ARG;
    }
    if (summary_path != NULL) {
        summary = fopen(summary_path, "wb");
        if (summary == NULL) {
            return PS_ERR_IO;
        }
        fprintf(summary,
                "{\n"
                "  \"suite\": \"scenario\",\n"
                "  \"results\": [\n");
    }
    for (i = 0U; i < count; i++) {
        ps_scenario_t scenario;
        ps_err_t err;
        int ok;
        if (paths[i] == NULL) {
            failed++;
            ok = 0;
        } else {
            err = ps_scenario_load(paths[i], &scenario);
            if (err == PS_OK) {
                err = ps_scenario_run(&scenario);
            }
            ps_scenario_free(&scenario);
            ok = err == PS_OK;
            if (ok) {
                passed++;
            } else {
                failed++;
            }
        }
        if (summary != NULL) {
            fprintf(summary,
                    "    {\"scenario\":\"%s\",\"status\":\"%s\"}%s\n",
                    paths[i] == NULL ? "" : paths[i],
                    ok ? "pass" : "fail",
                    i + 1U == count ? "" : ",");
        }
    }
    if (summary != NULL) {
        fprintf(summary,
                "  ],\n"
                "  \"passed\": %llu,\n"
                "  \"failed\": %llu,\n"
                "  \"status\": \"%s\"\n"
                "}\n",
                (unsigned long long)passed,
                (unsigned long long)failed,
                failed == 0U ? "pass" : "fail");
        fclose(summary);
    }
    *out_passed = passed;
    *out_failed = failed;
    return failed == 0U ? PS_OK : PS_ERR_PARSE;
}
