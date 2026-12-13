#include "phantomstub/spec.h"

#include "cJSON.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

ps_err_t ps_spec_init(ps_device_spec_t *spec) {
    if (spec == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    spec->path = NULL;
    spec->name = NULL;
    spec->kind = PS_DEVICE_KIND_RESMGR;
    spec->update_rate_hz = 0;
    spec->behavior = NULL;
    return ps_behavior_config_init(&spec->behavior_config);
}

void ps_spec_free(ps_device_spec_t *spec) {
    if (spec == NULL) {
        return;
    }
    free((void *)spec->path);
    free((void *)spec->name);
    free((void *)spec->behavior);
    free((void *)spec->behavior_config.script_samples);
    free((void *)spec->behavior_config.script_file);
    free((void *)spec->behavior_config.replay_times_ns);
    free((void *)spec->behavior_config.replay_values);
    free((void *)spec->behavior_config.replay_file);
    spec->path = NULL;
    spec->name = NULL;
    spec->kind = PS_DEVICE_KIND_RESMGR;
    spec->update_rate_hz = 0;
    spec->behavior = NULL;
    (void)ps_behavior_config_init(&spec->behavior_config);
}

/* Read an entire file into a freshly allocated, null-terminated buffer.
 * Returns PS_OK and sets *out_buf / *out_len, or an error code on failure.
 * Caller must free(*out_buf). */
static ps_err_t read_file(const char *filename, char **out_buf, size_t *out_len) {
    if (filename == NULL || out_buf == NULL || out_len == NULL) {
        return PS_ERR_INVALID_ARG;
    }

    FILE *fp = fopen(filename, "rb");
    if (fp == NULL) {
        return PS_ERR_IO;
    }

    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return PS_ERR_IO;
    }
    long file_len = ftell(fp);
    if (file_len < 0) {
        fclose(fp);
        return PS_ERR_IO;
    }
    if (fseek(fp, 0, SEEK_SET) != 0) {
        fclose(fp);
        return PS_ERR_IO;
    }

    char *buf = (char *)malloc((size_t)file_len + 1);
    if (buf == NULL) {
        fclose(fp);
        return PS_ERR_NOMEM;
    }

    size_t read_len = fread(buf, 1, (size_t)file_len, fp);
    fclose(fp);
    if (read_len != (size_t)file_len) {
        free(buf);
        return PS_ERR_IO;
    }
    buf[file_len] = '\0';

    *out_buf = buf;
    *out_len = (size_t)file_len;
    return PS_OK;
}

/* Copy a cJSON string value into a freshly allocated buffer.
 * Returns PS_OK, PS_ERR_NOMEM on allocation failure, or PS_ERR_INVALID_ARG
 * if the item is not a string or is NULL. */
static ps_err_t copy_string(const cJSON *item, const char **out_str) {
    if (item == NULL || !cJSON_IsString(item) || out_str == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    const char *val = cJSON_GetStringValue(item);
    if (val == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    size_t len = strlen(val) + 1;
    char *copy = (char *)malloc(len);
    if (copy == NULL) {
        return PS_ERR_NOMEM;
    }
    memcpy(copy, val, len);
    *out_str = copy;
    return PS_OK;
}

/* Parse the "kind" field: "resmgr" or "ipc". */
static ps_err_t parse_kind(const cJSON *item, ps_device_kind_t *out_kind) {
    if (item == NULL || !cJSON_IsString(item)) {
        return PS_ERR_INVALID_ARG;
    }
    const char *val = cJSON_GetStringValue(item);
    if (val == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    if (strcmp(val, "resmgr") == 0) {
        *out_kind = PS_DEVICE_KIND_RESMGR;
        return PS_OK;
    }
    if (strcmp(val, "ipc") == 0) {
        *out_kind = PS_DEVICE_KIND_IPC;
        return PS_OK;
    }
    return PS_ERR_SPEC_INVALID_KIND;
}

/* Validate that a string field is non-empty. */
static ps_err_t validate_non_empty(const char *str) {
    if (str == NULL || str[0] == '\0') {
        return PS_ERR_SPEC_INVALID_PATH;  /* reuse for any empty required string */
    }
    return PS_OK;
}

static ps_err_t parse_optional_behavior_number(cJSON *object, const char *name,
                                               double *out_value) {
    cJSON *item = cJSON_GetObjectItemCaseSensitive(object, name);
    if (item == NULL) {
        return PS_OK;
    }
    if (!cJSON_IsNumber(item)) {
        return PS_ERR_SPEC_INVALID_BEHAVIOR;
    }

    double value = cJSON_GetNumberValue(item);
    if (!isfinite(value)) {
        return PS_ERR_SPEC_INVALID_BEHAVIOR;
    }
    *out_value = value;
    return PS_OK;
}

static ps_err_t parse_scripted_config(cJSON *item,
                                      ps_behavior_config_t *config) {
    cJSON *values = cJSON_GetObjectItemCaseSensitive(item, "values");
    cJSON *value_item;
    double *samples;
    size_t count;
    size_t i = 0;

    if (values == NULL) {
        values = cJSON_GetObjectItemCaseSensitive(item, "samples");
    }
    if (values == NULL) {
        values = cJSON_GetObjectItemCaseSensitive(item, "script");
    }

    cJSON *file_item = cJSON_GetObjectItemCaseSensitive(item, "script_file");
    if (file_item == NULL) {
        file_item = cJSON_GetObjectItemCaseSensitive(item, "file");
    }
    if (file_item != NULL) {
        if (!cJSON_IsString(file_item) ||
            cJSON_GetStringValue(file_item) == NULL ||
            cJSON_GetStringValue(file_item)[0] == '\0') {
            return PS_ERR_SPEC_INVALID_BEHAVIOR;
        }
        size_t len = strlen(cJSON_GetStringValue(file_item)) + 1;
        char *copy = (char *)malloc(len);
        if (copy == NULL) {
            return PS_ERR_NOMEM;
        }
        memcpy(copy, cJSON_GetStringValue(file_item), len);
        config->script_file = copy;
    }

    if (values != NULL) {
        if (!cJSON_IsArray(values) ||
            cJSON_GetArraySize(values) == 0) {
            return PS_ERR_SPEC_INVALID_BEHAVIOR;
        }
        count = (size_t)cJSON_GetArraySize(values);
        samples = (double *)malloc(count * sizeof(*samples));
        if (samples == NULL) {
            return PS_ERR_NOMEM;
        }
        cJSON_ArrayForEach(value_item, values) {
            if (!cJSON_IsNumber(value_item) ||
                !isfinite(cJSON_GetNumberValue(value_item))) {
                free(samples);
                return PS_ERR_SPEC_INVALID_BEHAVIOR;
            }
            samples[i++] = cJSON_GetNumberValue(value_item);
        }
        config->script_samples = samples;
        config->script_sample_count = count;
    }

    cJSON *step_item = cJSON_GetObjectItemCaseSensitive(item, "step_sec");
    if (step_item == NULL) {
        step_item = cJSON_GetObjectItemCaseSensitive(item, "step");
    }
    if (step_item != NULL) {
        if (!cJSON_IsNumber(step_item) ||
            !isfinite(cJSON_GetNumberValue(step_item)) ||
            cJSON_GetNumberValue(step_item) <= 0.0) {
            return PS_ERR_SPEC_INVALID_BEHAVIOR;
        }
        config->script_step_sec = cJSON_GetNumberValue(step_item);
    }

    cJSON *loop_item = cJSON_GetObjectItemCaseSensitive(item, "loop");
    if (loop_item != NULL) {
        if (!cJSON_IsBool(loop_item)) {
            return PS_ERR_SPEC_INVALID_BEHAVIOR;
        }
        config->script_loop = cJSON_IsTrue(loop_item) ? 1 : 0;
    }

    cJSON *interpolate_item =
        cJSON_GetObjectItemCaseSensitive(item, "interpolate");
    if (interpolate_item != NULL) {
        if (!cJSON_IsBool(interpolate_item)) {
            return PS_ERR_SPEC_INVALID_BEHAVIOR;
        }
        config->script_interpolate = cJSON_IsTrue(interpolate_item) ? 1 : 0;
    }
    cJSON *mode_item = cJSON_GetObjectItemCaseSensitive(item, "mode");
    if (mode_item != NULL) {
        if (!cJSON_IsString(mode_item)) {
            return PS_ERR_SPEC_INVALID_BEHAVIOR;
        }
        const char *mode = cJSON_GetStringValue(mode_item);
        if (strcmp(mode, "hold") == 0) {
            config->script_loop = 0;
            config->script_interpolate = 0;
        } else if (strcmp(mode, "loop") == 0) {
            config->script_loop = 1;
            config->script_interpolate = 0;
        } else if (strcmp(mode, "interpolate") == 0) {
            config->script_loop = 0;
            config->script_interpolate = 1;
        } else if (strcmp(mode, "loop_interpolate") == 0 ||
                   strcmp(mode, "interpolate_loop") == 0) {
            config->script_loop = 1;
            config->script_interpolate = 1;
        } else {
            return PS_ERR_SPEC_INVALID_BEHAVIOR;
        }
    }
    if (config->script_file == NULL &&
        config->script_sample_count == 0) {
        return PS_ERR_SPEC_INVALID_BEHAVIOR;
    }
    return PS_OK;
}

static ps_err_t parse_behavior_config(cJSON *item,
                                     ps_behavior_config_t *config) {
    if (!cJSON_IsObject(item) || config == NULL) {
        return PS_ERR_SPEC_INVALID_BEHAVIOR;
    }

    ps_err_t err = parse_optional_behavior_number(
        item, "amplitude", &config->amplitude);
    if (err != PS_OK) {
        return err;
    }
    err = parse_optional_behavior_number(
        item, "frequency_hz", &config->frequency_hz);
    if (err != PS_OK) {
        return err;
    }
    err = parse_optional_behavior_number(item, "offset", &config->offset);
    if (err != PS_OK) {
        return err;
    }
    err = parse_optional_behavior_number(
        item, "period_sec", &config->period_sec);
    if (err != PS_OK) {
        return err;
    }
    if (config->frequency_hz <= 0.0 || config->period_sec <= 0.0) {
        return PS_ERR_SPEC_INVALID_BEHAVIOR;
    }
    return PS_OK;
}

/* Parse and load a device spec from a JSON file into ps_device_spec_t.
 * Validates all fields and returns clear error codes.
 *
 * Supported JSON fields:
 *   - name:   required string
 *   - path:   required string (path for resmgr, service name for IPC)
 *   - kind:   optional string, "resmgr" or "ipc", default "resmgr"
 *   - update_rate_hz:  optional integer, >= 0, default 0
 *   - behavior: optional supported behavior name
 *   - behavior_config: optional behavior parameters
 *
 * Returns PS_OK on success, or a descriptive ps_err_t on failure.
 */
ps_err_t ps_spec_load(const char *filename, ps_device_spec_t *spec) {
    if (filename == NULL || spec == NULL) {
        return PS_ERR_INVALID_ARG;
    }

    /* Start from a clean, initialized state. */
    ps_err_t err = ps_spec_init(spec);
    if (err != PS_OK) {
        return err;
    }

    char *file_buf = NULL;
    size_t file_len = 0;
    err = read_file(filename, &file_buf, &file_len);
    if (err != PS_OK) {
        return err;
    }

    cJSON *root = cJSON_Parse(file_buf);
    free(file_buf);
    file_buf = NULL;
    if (root == NULL) {
        return PS_ERR_PARSE;
    }

    /* name: required string */
    if (!cJSON_HasObjectItem(root, "name")) {
        cJSON_Delete(root);
        return PS_ERR_SPEC_MISSING_FIELD;
    }
    cJSON *name_item = cJSON_GetObjectItemCaseSensitive(root, "name");
    err = copy_string(name_item, &spec->name);
    if (err != PS_OK) {
        cJSON_Delete(root);
        return err;
    }
    err = validate_non_empty(spec->name);
    if (err != PS_OK) {
        cJSON_Delete(root);
        return err;
    }

    /* path: required string */
    if (!cJSON_HasObjectItem(root, "path")) {
        cJSON_Delete(root);
        return PS_ERR_SPEC_MISSING_FIELD;
    }
    cJSON *path_item = cJSON_GetObjectItemCaseSensitive(root, "path");
    err = copy_string(path_item, &spec->path);
    if (err != PS_OK) {
        cJSON_Delete(root);
        return err;
    }
    err = validate_non_empty(spec->path);
    if (err != PS_OK) {
        cJSON_Delete(root);
        return err;
    }

    /* kind: optional string, default resmgr */
    if (cJSON_HasObjectItem(root, "kind")) {
        cJSON *kind_item = cJSON_GetObjectItemCaseSensitive(root, "kind");
        err = parse_kind(kind_item, &spec->kind);
        if (err != PS_OK) {
            cJSON_Delete(root);
            return err;
        }
    } else {
        spec->kind = PS_DEVICE_KIND_RESMGR;
    }

    /* update_rate_hz: optional integer, default 0, must be >= 0 */
    if (cJSON_HasObjectItem(root, "update_rate_hz")) {
        cJSON *rate_item = cJSON_GetObjectItemCaseSensitive(root, "update_rate_hz");
        if (!cJSON_IsNumber(rate_item)) {
            cJSON_Delete(root);
            return PS_ERR_PARSE;
        }
        double rate = cJSON_GetNumberValue(rate_item);
        if (rate < 0) {
            cJSON_Delete(root);
            return PS_ERR_PARSE;
        }
        spec->update_rate_hz = (int)rate;
    }

    /* behavior: optional supported behavior name */
    if (cJSON_HasObjectItem(root, "behavior")) {
        cJSON *behavior_item = cJSON_GetObjectItemCaseSensitive(root, "behavior");
        if (cJSON_IsNull(behavior_item)) {
            spec->behavior = NULL;
        } else if (!cJSON_IsString(behavior_item)) {
            cJSON_Delete(root);
            return PS_ERR_SPEC_INVALID_BEHAVIOR;
        } else {
            ps_behavior_kind_t behavior_kind;
            err = copy_string(behavior_item, &spec->behavior);
            if (err == PS_OK) {
                err = ps_behavior_kind_parse(spec->behavior, &behavior_kind);
            }
            if (err != PS_OK) {
                cJSON_Delete(root);
                return err;
            }
        }
    }

    /* behavior_config: optional numeric source parameters */
    if (cJSON_HasObjectItem(root, "behavior_config")) {
        if (spec->behavior == NULL) {
            cJSON_Delete(root);
            return PS_ERR_SPEC_INVALID_BEHAVIOR;
        }
        cJSON *config_item =
            cJSON_GetObjectItemCaseSensitive(root, "behavior_config");
        err = parse_behavior_config(config_item, &spec->behavior_config);
        if (err != PS_OK) {
            cJSON_Delete(root);
            return err;
        }
        if (strcmp(spec->behavior, "scripted") == 0) {
            err = parse_scripted_config(config_item,
                                         &spec->behavior_config);
            if (err != PS_OK) {
                cJSON_Delete(root);
                return err;
            }
        }
        if (strcmp(spec->behavior, "replay") == 0) {
            cJSON *file_item =
                cJSON_GetObjectItemCaseSensitive(config_item, "replay_file");
            if (file_item == NULL) {
                file_item =
                    cJSON_GetObjectItemCaseSensitive(config_item, "file");
            }
            if (!cJSON_IsString(file_item) ||
                cJSON_GetStringValue(file_item) == NULL ||
                cJSON_GetStringValue(file_item)[0] == '\0') {
                cJSON_Delete(root);
                return PS_ERR_SPEC_INVALID_BEHAVIOR;
            }
            err = copy_string(file_item,
                              &spec->behavior_config.replay_file);
            if (err != PS_OK) {
                cJSON_Delete(root);
                return err;
            }
            cJSON *loop_item =
                cJSON_GetObjectItemCaseSensitive(config_item, "loop");
            if (loop_item != NULL) {
                if (!cJSON_IsBool(loop_item)) {
                    cJSON_Delete(root);
                    return PS_ERR_SPEC_INVALID_BEHAVIOR;
                }
                spec->behavior_config.replay_loop =
                    cJSON_IsTrue(loop_item) ? 1 : 0;
            }
        }
    }

    cJSON_Delete(root);
    return PS_OK;
}
