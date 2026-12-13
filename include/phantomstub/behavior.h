#ifndef PHANTOMSTUB_BEHAVIOR_H
#define PHANTOMSTUB_BEHAVIOR_H

#include "phantomstub/error.h"
#include <stddef.h>

typedef enum {
    PS_BEHAVIOR_CONSTANT = 0,
    PS_BEHAVIOR_RAMP,
    PS_BEHAVIOR_SINE,
    PS_BEHAVIOR_STEP,
    PS_BEHAVIOR_SCRIPTED,
    PS_BEHAVIOR_REPLAY
} ps_behavior_kind_t;

typedef struct {
    double amplitude;
    double frequency_hz;
    double offset;
    double period_sec;
    double *script_samples;
    size_t script_sample_count;
    double script_step_sec;
    int script_loop;
    int script_interpolate;
    const char *script_file;
} ps_behavior_config_t;

typedef struct {
    ps_behavior_kind_t kind;
    ps_behavior_config_t config;
    int initialized;
} ps_behavior_t;

ps_err_t ps_behavior_config_init(ps_behavior_config_t *config);
ps_err_t ps_behavior_kind_parse(const char *name, ps_behavior_kind_t *out_kind);
ps_err_t ps_behavior_init(ps_behavior_t *beh, ps_behavior_kind_t kind);
ps_err_t ps_behavior_init_config(ps_behavior_t *beh, ps_behavior_kind_t kind,
                                 const ps_behavior_config_t *config);
ps_err_t ps_behavior_script_init(ps_behavior_t *beh, const double *samples,
                                 size_t sample_count, double step_sec,
                                 int loop, int interpolate);
ps_err_t ps_behavior_script_load(ps_behavior_t *beh, const char *filename,
                                 double step_sec, int loop, int interpolate);
ps_err_t ps_behavior_sample(const ps_behavior_t *beh, double t_sec,
                            double *out_value);
void ps_behavior_free(ps_behavior_t *beh);

#endif /* PHANTOMSTUB_BEHAVIOR_H */
