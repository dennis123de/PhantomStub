#include "phantomstub/scenario.h"
#include "cJSON.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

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
    if (sc == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    return PS_OK;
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
