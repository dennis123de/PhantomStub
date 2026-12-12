#include "phantomstub/behavior.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

static const double PS_PI = 3.14159265358979323846;

static int is_supported_kind(ps_behavior_kind_t kind) {
    return kind == PS_BEHAVIOR_CONSTANT ||
           kind == PS_BEHAVIOR_RAMP ||
           kind == PS_BEHAVIOR_SINE ||
           kind == PS_BEHAVIOR_STEP;
}

static int is_valid_config(const ps_behavior_config_t *config) {
    return config != NULL &&
           isfinite(config->amplitude) &&
           isfinite(config->frequency_hz) && config->frequency_hz > 0.0 &&
           isfinite(config->offset) &&
           isfinite(config->period_sec) && config->period_sec > 0.0;
}

ps_err_t ps_behavior_config_init(ps_behavior_config_t *config) {
    if (config == NULL) {
        return PS_ERR_INVALID_ARG;
    }

    config->amplitude = 1.0;
    config->frequency_hz = 1.0;
    config->offset = 0.0;
    config->period_sec = 1.0;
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

    if (beh == NULL) {
        return PS_ERR_INVALID_ARG;
    }
    beh->initialized = 0;
    if (kind == PS_BEHAVIOR_SCRIPTED || kind == PS_BEHAVIOR_REPLAY) {
        return PS_ERR_UNSUPPORTED;
    }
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

    beh->kind = kind;
    beh->config = *config;
    beh->initialized = 1;
    return PS_OK;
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
        default:
            return PS_ERR_UNSUPPORTED;
    }
    if (!isfinite(value)) {
        return PS_ERR_INVALID_ARG;
    }

    *out_value = value;
    return PS_OK;
}

void ps_behavior_free(ps_behavior_t *beh) {
    if (beh == NULL) {
        return;
    }
    beh->kind = PS_BEHAVIOR_CONSTANT;
    beh->config.amplitude = 0.0;
    beh->config.frequency_hz = 0.0;
    beh->config.offset = 0.0;
    beh->config.period_sec = 0.0;
    beh->initialized = 0;
}
