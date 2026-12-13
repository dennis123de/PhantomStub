#include "phantomstub/behavior.h"

#include <math.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "cJSON.h"

static const double PS_PI = 3.14159265358979323846;

static int is_supported_kind(ps_behavior_kind_t kind) {
    return kind == PS_BEHAVIOR_CONSTANT ||
           kind == PS_BEHAVIOR_RAMP ||
           kind == PS_BEHAVIOR_SINE ||
           kind == PS_BEHAVIOR_STEP ||
           kind == PS_BEHAVIOR_SCRIPTED ||
           kind == PS_BEHAVIOR_REPLAY;
}

static int is_valid_config(const ps_behavior_config_t *config) {
    if (config == NULL ||
        !isfinite(config->amplitude) ||
        !isfinite(config->frequency_hz) || config->frequency_hz <= 0.0 ||
        !isfinite(config->offset) ||
        !isfinite(config->period_sec) || config->period_sec <= 0.0) {
        return 0;
    }
    if ((config->script_loop != 0 && config->script_loop != 1) ||
        (config->script_interpolate != 0 && config->script_interpolate != 1) ||
        !isfinite(config->script_step_sec) ||
        config->script_step_sec <= 0.0 ||
        (config->script_sample_count == 0 &&
         config->script_samples != NULL) ||
        (config->script_sample_count != 0 &&
         config->script_samples == NULL) ||
        (config->script_file != NULL && config->script_file[0] == '\0')) {
        return 0;
    }
    if ((config->replay_loop != 0 && config->replay_loop != 1) ||
        (config->replay_count == 0U &&
         (config->replay_times_ns != NULL || config->replay_values != NULL)) ||
        (config->replay_count != 0U &&
         (config->replay_times_ns == NULL || config->replay_values == NULL)) ||
        (config->replay_file != NULL && config->replay_file[0] == '\0')) {
        return 0;
    }
    return 1;
}

ps_err_t ps_behavior_config_init(ps_behavior_config_t *config) {
    if (config == NULL) {
        return PS_ERR_INVALID_ARG;
    }

    config->amplitude = 1.0;
    config->frequency_hz = 1.0;
    config->offset = 0.0;
    config->period_sec = 1.0;
    config->script_samples = NULL;
    config->script_sample_count = 0;
    config->script_step_sec = 1.0;
    config->script_loop = 0;
    config->script_interpolate = 0;
    config->script_file = NULL;
    config->replay_times_ns = NULL;
    config->replay_values = NULL;
    config->replay_count = 0U;
    config->replay_file = NULL;
    config->replay_loop = 0;
    return PS_OK;
}

ps_err_t ps_behavior_kind_parse(const char *name, ps_behavior_kind_t *out_kind) {
    if (name == NULL || out_kind == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    if (strcmp(name, "constant") == 0) {
        *out_kind = PS_BEHAVIOR_CONSTANT;
    } else if (strcmp(name, "ramp") == 0) {
        *out_kind = PS_BEHAVIOR_RAMP;
    } else if (strcmp(name, "sine") == 0) {
        *out_kind = PS_BEHAVIOR_SINE;
    } else if (strcmp(name, "step") == 0) {
        *out_kind = PS_BEHAVIOR_STEP;
    } else if (strcmp(name, "scripted") == 0) {
        *out_kind = PS_BEHAVIOR_SCRIPTED;
    } else if (strcmp(name, "replay") == 0) {
        *out_kind = PS_BEHAVIOR_REPLAY;
    } else {
        return PS_ERR_SPEC_INVALID_BEHAVIOR;
    }
    return PS_OK;
}

ps_err_t ps_behavior_init(ps_behavior_t *beh, ps_behavior_kind_t kind) {
    ps_behavior_config_t config;
    ps_err_t err;

    if (beh == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    err = ps_behavior_config_init(&config);
    if (err != PS_OK) {
        return err;
    }
    return ps_behavior_init_config(beh, kind, &config);
}

ps_err_t ps_behavior_init_config(ps_behavior_t *beh, ps_behavior_kind_t kind,
                                 const ps_behavior_config_t *config) {
    ps_behavior_config_t default_config;
    ps_behavior_config_t copied_config;
    double *script_copy = NULL;
    char *script_file_copy = NULL;
    uint64_t *replay_times_copy = NULL;
    double *replay_values_copy = NULL;

    if (beh == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    beh->initialized = 0;
    if (!is_supported_kind(kind)) {
        return PS_ERR_INVALID_ARG;
    }
    if (config == NULL) {
        ps_err_t err = ps_behavior_config_init(&default_config);
        if (err != PS_OK) {
            return err;
        }
        config = &default_config;
    }
    if (!is_valid_config(config)) {
        return PS_ERR_INVALID_ARG;
    }
    copied_config = *config;
    if (kind == PS_BEHAVIOR_REPLAY &&
        config->replay_file != NULL) {
        return ps_behavior_replay_init(beh, config->replay_file,
                                       config->replay_loop);
    }
    if (kind == PS_BEHAVIOR_SCRIPTED) {
        if (config->script_file != NULL) {
            ps_err_t file_err;
            file_err = ps_behavior_script_load(beh, config->script_file,
                                               config->script_step_sec,
                                               config->script_loop,
                                               config->script_interpolate);
            return file_err;
        }
        if (config->script_sample_count == 0 ||
            config->script_samples == NULL) {
            return PS_ERR_INVALID_ARG;
        }
        script_copy = (double *)malloc(
            config->script_sample_count * sizeof(*script_copy));
        if (script_copy == NULL) {
            return PS_ERR_NOMEM;
        }
        memcpy(script_copy, config->script_samples,
               config->script_sample_count * sizeof(*script_copy));
        copied_config.script_samples = script_copy;
    }
    if (kind == PS_BEHAVIOR_REPLAY) {
        if (config->replay_count == 0U ||
            config->replay_times_ns == NULL ||
            config->replay_values == NULL) {
            return PS_ERR_INVALID_ARG;
        }
        replay_times_copy = (uint64_t *)malloc(
            config->replay_count * sizeof(*replay_times_copy));
        replay_values_copy = (double *)malloc(
            config->replay_count * sizeof(*replay_values_copy));
        if (replay_times_copy == NULL || replay_values_copy == NULL) {
            free(replay_times_copy);
            free(replay_values_copy);
            return PS_ERR_NOMEM;
        }
        memcpy(replay_times_copy, config->replay_times_ns,
               config->replay_count * sizeof(*replay_times_copy));
        memcpy(replay_values_copy, config->replay_values,
               config->replay_count * sizeof(*replay_values_copy));
        copied_config.replay_times_ns = replay_times_copy;
        copied_config.replay_values = replay_values_copy;
        copied_config.replay_file = NULL;
    }
    if (copied_config.script_file != NULL) {
        size_t len = strlen(copied_config.script_file) + 1;
        script_file_copy = (char *)malloc(len);
        if (script_file_copy == NULL) {
            free(script_copy);
            return PS_ERR_NOMEM;
        }
        memcpy(script_file_copy, copied_config.script_file, len);
        copied_config.script_file = script_file_copy;
    }

    beh->kind = kind;
    beh->config = copied_config;
    beh->initialized = 1;
    return PS_OK;
}

ps_err_t ps_behavior_script_init(ps_behavior_t *beh, const double *samples,
                                 size_t sample_count, double step_sec,
                                 int loop, int interpolate) {
    ps_behavior_config_t config;
    size_t i;
    ps_err_t err;

    if (beh == NULL || samples == NULL || sample_count == 0 ||
        !isfinite(step_sec) || step_sec <= 0.0 ||
        (loop != 0 && loop != 1) ||
        (interpolate != 0 && interpolate != 1)) {
        return PS_ERR_INVALID_ARG;
    }
    for (i = 0; i < sample_count; i++) {
        if (!isfinite(samples[i])) {
            return PS_ERR_INVALID_ARG;
        }
    }
    err = ps_behavior_config_init(&config);
    if (err != PS_OK) {
        return err;
    }
    config.script_samples = (double *)samples;
    config.script_sample_count = sample_count;
    config.script_step_sec = step_sec;
    config.script_loop = loop;
    config.script_interpolate = interpolate;
    return ps_behavior_init_config(beh, PS_BEHAVIOR_SCRIPTED, &config);
}

ps_err_t ps_behavior_replay_init(ps_behavior_t *beh, const char *filename,
                                 int loop) {
    FILE *fp;
    char *buffer;
    long length;
    size_t read_len;
    cJSON *root;
    cJSON *events;
    cJSON *event;
    cJSON *time_item;
    cJSON *value_item;
    uint64_t *times;
    double *values;
    size_t count;
    size_t i = 0U;
    ps_behavior_config_t config;
    ps_err_t err;

    if (beh == NULL || filename == NULL || filename[0] == '\0' ||
        (loop != 0 && loop != 1)) {
        return PS_ERR_INVALID_ARG;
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
    read_len = fread(buffer, 1U, (size_t)length, fp);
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
    events = cJSON_IsArray(root) ? root :
             cJSON_GetObjectItemCaseSensitive(root, "events");
    if (!cJSON_IsArray(events) ||
        cJSON_GetArraySize(events) == 0) {
        cJSON_Delete(root);
        return PS_ERR_PARSE;
    }
    count = (size_t)cJSON_GetArraySize(events);
    times = (uint64_t *)malloc(count * sizeof(*times));
    values = (double *)malloc(count * sizeof(*values));
    if (times == NULL || values == NULL) {
        free(times);
        free(values);
        cJSON_Delete(root);
        return PS_ERR_NOMEM;
    }
    cJSON_ArrayForEach(event, events) {
        double number;
        if (!cJSON_IsObject(event)) {
            free(times);
            free(values);
            cJSON_Delete(root);
            return PS_ERR_PARSE;
        }
        time_item = cJSON_GetObjectItemCaseSensitive(event, "timestamp_ns");
        value_item = cJSON_GetObjectItemCaseSensitive(event, "value");
        if (!cJSON_IsNumber(time_item) || !cJSON_IsNumber(value_item) ||
            cJSON_GetNumberValue(time_item) < 0.0 ||
            cJSON_GetNumberValue(time_item) > 18446744073709551615.0 ||
            !isfinite(cJSON_GetNumberValue(value_item))) {
            free(times);
            free(values);
            cJSON_Delete(root);
            return PS_ERR_PARSE;
        }
        times[i] = (uint64_t)cJSON_GetNumberValue(time_item);
        number = cJSON_GetNumberValue(value_item);
        values[i] = number;
        i++;
    }
    cJSON_Delete(root);
    err = ps_behavior_config_init(&config);
    if (err == PS_OK) {
        config.replay_times_ns = times;
        config.replay_values = values;
        config.replay_count = count;
        config.replay_file = filename;
        config.replay_loop = loop;
        err = ps_behavior_init_config(beh, PS_BEHAVIOR_REPLAY, &config);
    }
    free(times);
    free(values);
    return err;
}

ps_err_t ps_behavior_script_load(ps_behavior_t *beh, const char *filename,
                                 double step_sec, int loop, int interpolate) {
    FILE *fp;
    char *buf = NULL;
    long length;
    size_t read_len;
    cJSON *root;
    cJSON *values;
    cJSON *item;
    double *samples = NULL;
    size_t count = 0;
    size_t i;
    ps_behavior_config_t config;
    ps_err_t err;

    if (beh == NULL || filename == NULL || filename[0] == '\0' ||
        !isfinite(step_sec) || step_sec <= 0.0 ||
        (loop != 0 && loop != 1) ||
        (interpolate != 0 && interpolate != 1)) {
        return PS_ERR_INVALID_ARG;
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
    buf = (char *)malloc((size_t)length + 1);
    if (buf == NULL) {
        fclose(fp);
        return PS_ERR_NOMEM;
    }
    read_len = fread(buf, 1, (size_t)length, fp);
    fclose(fp);
    if (read_len != (size_t)length) {
        free(buf);
        return PS_ERR_IO;
    }
    buf[length] = '\0';
    root = cJSON_Parse(buf);
    free(buf);
    if (root == NULL) {
        return PS_ERR_PARSE;
    }
    values = cJSON_IsArray(root) ? root :
             cJSON_GetObjectItemCaseSensitive(root, "values");
    if (values == NULL) {
        values = cJSON_GetObjectItemCaseSensitive(root, "samples");
    }
    if (!cJSON_IsArray(values) || cJSON_GetArraySize(values) == 0) {
        cJSON_Delete(root);
        return PS_ERR_PARSE;
    }
    count = (size_t)cJSON_GetArraySize(values);
    samples = (double *)malloc(count * sizeof(*samples));
    if (samples == NULL) {
        cJSON_Delete(root);
        return PS_ERR_NOMEM;
    }
    i = 0;
    cJSON_ArrayForEach(item, values) {
        if (!cJSON_IsNumber(item) ||
            !isfinite(cJSON_GetNumberValue(item))) {
            free(samples);
            cJSON_Delete(root);
            return PS_ERR_PARSE;
        }
        samples[i++] = cJSON_GetNumberValue(item);
    }
    cJSON_Delete(root);

    err = ps_behavior_config_init(&config);
    if (err == PS_OK) {
        config.script_samples = samples;
        config.script_sample_count = count;
        config.script_step_sec = step_sec;
        config.script_loop = loop;
        config.script_interpolate = interpolate;
        err = ps_behavior_init_config(beh, PS_BEHAVIOR_SCRIPTED, &config);
    }
    free(samples);
    return err;
}

ps_err_t ps_behavior_sample(const ps_behavior_t *beh, double t_sec,
                            double *out_value) {
    double value;

    if (beh == NULL || out_value == NULL || !isfinite(t_sec)) {
        return PS_ERR_INVALID_ARG;
    }
    if (!beh->initialized) {
        return PS_ERR_STATE;
    }
    if (!is_supported_kind(beh->kind) || !is_valid_config(&beh->config)) {
        return PS_ERR_INVALID_ARG;
    }

    switch (beh->kind) {
        case PS_BEHAVIOR_CONSTANT:
            value = beh->config.offset;
            break;
        case PS_BEHAVIOR_RAMP:
            value = beh->config.offset +
                    beh->config.amplitude *
                    (fmod(t_sec, beh->config.period_sec) /
                     beh->config.period_sec);
            break;
        case PS_BEHAVIOR_SINE:
            value = beh->config.offset +
                    beh->config.amplitude *
                    sin(2.0 * PS_PI * beh->config.frequency_hz * t_sec);
            break;
        case PS_BEHAVIOR_STEP:
            value = t_sec < beh->config.period_sec
                        ? beh->config.offset
                        : beh->config.offset + beh->config.amplitude;
            break;
        case PS_BEHAVIOR_REPLAY: {
            uint64_t timestamp_ns;
            size_t i;
            double position_ns = t_sec * 1000000000.0;
            if (beh->config.replay_count == 0U ||
                beh->config.replay_times_ns == NULL ||
                beh->config.replay_values == NULL) {
                return PS_ERR_INVALID_ARG;
            }
            if (position_ns < 0.0) {
                position_ns = 0.0;
            }
            if (position_ns > 18446744073709551615.0) {
                position_ns = 18446744073709551615.0;
            }
            timestamp_ns = (uint64_t)position_ns;
            if (beh->config.replay_loop &&
                beh->config.replay_count != 0U) {
                uint64_t duration =
                    beh->config.replay_times_ns[
                        beh->config.replay_count - 1U] -
                    beh->config.replay_times_ns[0U];
                if (duration != 0U &&
                    timestamp_ns >= beh->config.replay_times_ns[0U]) {
                    timestamp_ns =
                        beh->config.replay_times_ns[0U] +
                        (timestamp_ns - beh->config.replay_times_ns[0U]) %
                        duration;
                }
            }
            value = beh->config.replay_values[
                beh->config.replay_count - 1U];
            for (i = 0U; i < beh->config.replay_count; i++) {
                if (timestamp_ns <= beh->config.replay_times_ns[i]) {
                    value = beh->config.replay_values[i];
                    break;
                }
            }
            break;
        }
        case PS_BEHAVIOR_SCRIPTED: {
            const double duration =
                (double)beh->config.script_sample_count *
                beh->config.script_step_sec;
            double position;
            size_t index;

            if (beh->config.script_sample_count == 0 ||
                beh->config.script_samples == NULL) {
                return PS_ERR_INVALID_ARG;
            }
            position = t_sec;
            if (position < 0.0) {
                position = 0.0;
            } else if (beh->config.script_loop) {
                position = fmod(position, duration);
                if (position < 0.0) {
                    position += duration;
                }
            } else if (position >= duration) {
                position = duration;
            }

            index = (size_t)(position / beh->config.script_step_sec);
            if (index >= (size_t)beh->config.script_sample_count) {
                value = beh->config.script_samples[
                    beh->config.script_sample_count - 1];
            } else if (!beh->config.script_interpolate ||
                       index + 1 ==
                           (size_t)beh->config.script_sample_count) {
                value = beh->config.script_samples[index];
            } else {
                double local =
                    (position - (double)index * beh->config.script_step_sec) /
                    beh->config.script_step_sec;
                value = beh->config.script_samples[index] +
                        local * (beh->config.script_samples[index + 1] -
                                 beh->config.script_samples[index]);
            }
            break;
        }
        default:
            return PS_ERR_UNSUPPORTED;
    }
    if (!isfinite(value)) {
        return PS_ERR_INVALID_ARG;
    }

    *out_value = value;
    return PS_OK;
}

ps_err_t ps_behavior_timer_init(ps_behavior_timer_t *timer,
                                const ps_behavior_t *behavior,
                                const ps_device_state_machine_t *state,
                                uint32_t update_rate_hz) {
    if (timer == NULL || behavior == NULL || state == NULL ||
        !behavior->initialized || update_rate_hz == 0U) {
        return PS_ERR_INVALID_ARG;
    }

    timer->behavior = behavior;
    timer->state = state;
    timer->update_rate_hz = update_rate_hz;
    timer->started_ns = ps_os_now_ns();
    timer->last_update_ns = timer->started_ns;
    timer->last_value = 0.0;
    timer->has_update = 0;
    timer->initialized = 1;
    return PS_OK;
}

ps_err_t ps_behavior_timer_update(ps_behavior_timer_t *timer,
                                  double *out_value, int *out_updated) {
    ps_device_state_t state;
    uint64_t now;
    uint64_t interval_ns;
    uint64_t elapsed_ns;
    double t_sec;
    double value;
    ps_err_t err;

    if (timer == NULL || out_value == NULL ||
        out_updated == NULL || !timer->initialized) {
        return PS_ERR_INVALID_ARG;
    }
    *out_updated = 0;
    err = ps_device_state_get(timer->state, &state);
    if (err != PS_OK) {
        return err;
    }
    if (state != PS_DEVICE_STATE_READY &&
        state != PS_DEVICE_STATE_DEGRADED) {
        return PS_ERR_STATE;
    }

    now = ps_os_now_ns();
    if (now < timer->last_update_ns) {
        return PS_ERR_INVALID_ARG;
    }
    interval_ns = 1000000000ULL / (uint64_t)timer->update_rate_hz;
    if (interval_ns == 0U) {
        interval_ns = 1U;
    }
    if (!timer->has_update ||
        now - timer->last_update_ns >= interval_ns) {
        elapsed_ns = now - timer->started_ns;
        t_sec = (double)elapsed_ns / 1000000000.0;
        err = ps_behavior_sample(timer->behavior, t_sec, &value);
        if (err != PS_OK) {
            return err;
        }
        timer->last_update_ns = now;
        timer->last_value = value;
        timer->has_update = 1;
        *out_updated = 1;
    } else {
        value = timer->last_value;
    }

    *out_value = value;
    return PS_OK;
}

void ps_behavior_timer_reset(ps_behavior_timer_t *timer) {
    if (timer == NULL) {
        return;
    }
    if (timer->initialized) {
        timer->started_ns = ps_os_now_ns();
        timer->last_update_ns = timer->started_ns;
        timer->last_value = 0.0;
        timer->has_update = 0;
    }
}

void ps_behavior_free(ps_behavior_t *beh) {
    if (beh == NULL) {
        return;
    }
    if (beh->initialized) {
        free((void *)beh->config.script_samples);
        free((void *)beh->config.script_file);
        free((void *)beh->config.replay_times_ns);
        free((void *)beh->config.replay_values);
        free((void *)beh->config.replay_file);
    }
    beh->kind = PS_BEHAVIOR_CONSTANT;
    beh->config.amplitude = 0.0;
    beh->config.frequency_hz = 0.0;
    beh->config.offset = 0.0;
    beh->config.period_sec = 0.0;
    beh->config.script_samples = NULL;
    beh->config.script_sample_count = 0;
    beh->config.script_step_sec = 1.0;
    beh->config.script_loop = 0;
    beh->config.script_interpolate = 0;
    beh->config.script_file = NULL;
    beh->config.replay_times_ns = NULL;
    beh->config.replay_values = NULL;
    beh->config.replay_count = 0U;
    beh->config.replay_file = NULL;
    beh->config.replay_loop = 0;
    beh->initialized = 0;
}
