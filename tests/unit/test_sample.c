#include <math.h>
#include <stdio.h>
#include <string.h>
#include "test_harness.h"
#include "phantomstub/phantomstub.h"
#include "../demo/demo_target/demo_target.h"

static int test_prng_deterministic_stub(void) {
    ps_prng_t a;
    ps_prng_t b;
    ps_prng_t c;
    ps_prng_t zero_a;
    ps_prng_t zero_b;
    static const uint32_t golden[] = {
        0x56CE4AB7U, 0xC841EB53U, 0xCA466BE0U, 0xF1ACC733U,
        0xC3AF4DD7U, 0xD5F30C22U, 0x3447BE26U, 0x70977E1BU
    };
    size_t i;

    ps_prng_seed(&a, 42U);
    ps_prng_seed(&b, 42U);
    ps_prng_seed(&c, 43U);
    for (i = 0; i < sizeof(golden) / sizeof(golden[0]); i++) {
        uint32_t actual_a = ps_prng_next_u32(&a);
        PS_ASSERT(actual_a == golden[i]);
        PS_ASSERT(actual_a == ps_prng_next_u32(&b));
        PS_ASSERT(actual_a != ps_prng_next_u32(&c));
    }

    ps_prng_seed(&zero_a, 0U);
    ps_prng_seed(&zero_b, 0U);
    PS_ASSERT(ps_prng_next_u32(&zero_a) == ps_prng_next_u32(&zero_b));

    {
        FILE *golden_file = fopen("tests/golden/prng_vectors.txt", "r");
        char line[32];
        size_t golden_index = 0;
        PS_ASSERT(golden_file != NULL);
        if (golden_file != NULL) {
            ps_prng_seed(&a, 42U);
            while (fgets(line, sizeof(line), golden_file) != NULL) {
                unsigned int expected;
                if (line[0] == '#' || sscanf(line, "%x", &expected) != 1) {
                    continue;
                }
                PS_ASSERT(golden_index <
                          sizeof(golden) / sizeof(golden[0]));
                PS_ASSERT(ps_prng_next_u32(&a) ==
                          (uint32_t)expected);
                golden_index++;
            }
            fclose(golden_file);
            PS_ASSERT(golden_index ==
                      sizeof(golden) / sizeof(golden[0]));
        }
    }

    ps_prng_seed(&a, 1234U);
    for (i = 0; i < 1000U; i++) {
        double unit = ps_prng_next_unit(&a);
        float unit_float = ps_prng_next_float(&a);
        int32_t bounded = ps_prng_next_int(&a, -10, 10);
        double normal = ps_prng_next_normal(&a);
        PS_ASSERT(unit >= 0.0 && unit < 1.0);
        PS_ASSERT(unit_float >= 0.0F && unit_float < 1.0F);
        PS_ASSERT(bounded >= -10 && bounded <= 10);
        PS_ASSERT(isfinite(normal));
    }
    return 0;
}

static int test_mock_os_sleep(void) {
    uint64_t t0 = ps_os_now_ns();
    PS_ASSERT_EQ_INT(ps_os_sleep_ms(10U), PS_OK);
    PS_ASSERT(ps_os_now_ns() >= t0 + 10000000ULL);
    return 0;
}

static int test_error_strings_human_readable(void) {
    PS_ASSERT(strcmp(ps_err_str(PS_OK), "ok") == 0);
    PS_ASSERT(strcmp(ps_err_str(PS_ERR_INVALID_ARG), "invalid argument") == 0);
    PS_ASSERT(strcmp(ps_err_str(PS_ERR_NOMEM), "out of memory") == 0);
    PS_ASSERT(strcmp(ps_err_str(PS_ERR_IO), "i/o error") == 0);
    PS_ASSERT(strcmp(ps_err_str(PS_ERR_PARSE), "parse error") == 0);
    PS_ASSERT(strcmp(ps_err_str(PS_ERR_NOT_FOUND), "not found") == 0);
    PS_ASSERT(strcmp(ps_err_str(PS_ERR_UNSUPPORTED), "unsupported") == 0);
    PS_ASSERT(strcmp(ps_err_str(PS_ERR_TIMEOUT), "timeout") == 0);
    PS_ASSERT(strcmp(ps_err_str(PS_ERR_STATE), "invalid state") == 0);
    PS_ASSERT(strcmp(ps_err_str((ps_err_t)-99), "unknown error") == 0);
    return 0;
}

static int test_log_level_filtering(void) {
    PS_ASSERT(ps_log_get_level() == PS_LOG_INFO);
    ps_log_set_level(PS_LOG_ERROR);
    PS_ASSERT(ps_log_get_level() == PS_LOG_ERROR);
    ps_log_set_level(PS_LOG_DEBUG);
    PS_ASSERT(ps_log_get_level() == PS_LOG_DEBUG);
    ps_log_set_level(PS_LOG_INFO);
    return 0;
}

static int test_os_mock_clock(void) {
    ps_os_mock_set_now_ns(1234567890ULL);
    PS_ASSERT(ps_os_now_ns() == 1234567890ULL);
    ps_os_mock_set_now_ns(0ULL);
    PS_ASSERT(ps_os_now_ns() == 0ULL);
    return 0;
}

static int test_os_mock_sleep_advances_time(void) {
    ps_os_mock_set_now_ns(1000000000ULL); /* 1 second */
    PS_ASSERT_EQ_INT(ps_os_sleep_ms(10U), PS_OK);
    PS_ASSERT(ps_os_now_ns() == 1000000000ULL + 10000000ULL); /* +10 ms */
    return 0;
}

static int assert_behavior_sample(ps_behavior_t *behavior, double t_sec,
                                  double expected) {
    double first;
    double second;

    PS_ASSERT_EQ_INT(ps_behavior_sample(behavior, t_sec, &first), PS_OK);
    PS_ASSERT_EQ_INT(ps_behavior_sample(behavior, t_sec, &second), PS_OK);
    PS_ASSERT(fabs(first - expected) < 1e-12);
    PS_ASSERT(memcmp(&first, &second, sizeof(first)) == 0);
    return 0;
}

static int test_behavior_sources(void) {
    ps_behavior_config_t config;
    ps_behavior_t behavior;
    double sample;

    PS_ASSERT_EQ_INT(ps_behavior_config_init(&config), PS_OK);
    PS_ASSERT(config.amplitude == 1.0);
    PS_ASSERT(config.frequency_hz == 1.0);
    PS_ASSERT(config.offset == 0.0);
    PS_ASSERT(config.period_sec == 1.0);
    PS_ASSERT_EQ_INT(ps_behavior_init(&behavior, PS_BEHAVIOR_CONSTANT), PS_OK);
    PS_ASSERT_EQ_INT(assert_behavior_sample(&behavior, 12.5, 0.0), 0);

    config.amplitude = 2.0;
    config.offset = 3.5;
    PS_ASSERT_EQ_INT(ps_behavior_init_config(&behavior, PS_BEHAVIOR_CONSTANT,
                                             &config),
                     PS_OK);
    PS_ASSERT_EQ_INT(assert_behavior_sample(&behavior, 2.0, 3.5), 0);

    config.amplitude = 8.0;
    config.offset = -2.0;
    config.period_sec = 4.0;
    PS_ASSERT_EQ_INT(ps_behavior_init_config(&behavior, PS_BEHAVIOR_RAMP,
                                             &config),
                     PS_OK);
    PS_ASSERT_EQ_INT(assert_behavior_sample(&behavior, 0.0, -2.0), 0);
    PS_ASSERT_EQ_INT(assert_behavior_sample(&behavior, 1.0, 0.0), 0);
    PS_ASSERT_EQ_INT(assert_behavior_sample(&behavior, 5.0, 0.0), 0);

    config.amplitude = 2.0;
    config.frequency_hz = 0.25;
    config.offset = 1.0;
    config.period_sec = 4.0;
    PS_ASSERT_EQ_INT(ps_behavior_init_config(&behavior, PS_BEHAVIOR_SINE,
                                             &config),
                     PS_OK);
    PS_ASSERT_EQ_INT(assert_behavior_sample(&behavior, 1.0, 3.0), 0);
    PS_ASSERT_EQ_INT(assert_behavior_sample(&behavior, 3.0, -1.0), 0);

    config.amplitude = 5.0;
    config.offset = -1.0;
    config.period_sec = 2.0;
    PS_ASSERT_EQ_INT(ps_behavior_init_config(&behavior, PS_BEHAVIOR_STEP,
                                             &config),
                     PS_OK);
    PS_ASSERT_EQ_INT(assert_behavior_sample(&behavior, 1.999, -1.0), 0);
    PS_ASSERT_EQ_INT(assert_behavior_sample(&behavior, 2.0, 4.0), 0);

    PS_ASSERT_EQ_INT(ps_behavior_kind_parse("constant", &behavior.kind), PS_OK);
    PS_ASSERT_EQ_INT(behavior.kind, PS_BEHAVIOR_CONSTANT);
    PS_ASSERT_EQ_INT(ps_behavior_kind_parse("not-a-source", &behavior.kind),
                     PS_ERR_SPEC_INVALID_BEHAVIOR);
    PS_ASSERT_EQ_INT(ps_behavior_kind_parse(NULL, &behavior.kind),
                     PS_ERR_INVALID_ARG);

    PS_ASSERT_EQ_INT(ps_behavior_init_config(&behavior, PS_BEHAVIOR_SCRIPTED,
                                             &config),
                     PS_ERR_INVALID_ARG);
    PS_ASSERT_EQ_INT(ps_behavior_init_config(&behavior,
                                             (ps_behavior_kind_t)99, &config),
                     PS_ERR_INVALID_ARG);
    config.frequency_hz = 0.0;
    PS_ASSERT_EQ_INT(ps_behavior_init_config(&behavior, PS_BEHAVIOR_SINE,
                                             &config), PS_ERR_INVALID_ARG);
    config.frequency_hz = 1.0;
    config.period_sec = 0.0;
    PS_ASSERT_EQ_INT(ps_behavior_init_config(&behavior, PS_BEHAVIOR_RAMP,
                                             &config), PS_ERR_INVALID_ARG);
    config.period_sec = 1.0;
    config.offset = INFINITY;
    PS_ASSERT_EQ_INT(ps_behavior_init_config(&behavior, PS_BEHAVIOR_CONSTANT,
                                             &config), PS_ERR_INVALID_ARG);

    PS_ASSERT_EQ_INT(ps_behavior_sample(&behavior, 0.0, &sample), PS_ERR_STATE);
    PS_ASSERT_EQ_INT(ps_behavior_sample(NULL, 0.0, &sample), PS_ERR_INVALID_ARG);
    PS_ASSERT_EQ_INT(ps_behavior_init(&behavior, PS_BEHAVIOR_CONSTANT), PS_OK);
    PS_ASSERT_EQ_INT(ps_behavior_sample(&behavior, NAN, &sample),
                     PS_ERR_INVALID_ARG);
    PS_ASSERT_EQ_INT(ps_behavior_sample(&behavior, 0.0, NULL),
                     PS_ERR_INVALID_ARG);
    ps_behavior_free(&behavior);
    PS_ASSERT_EQ_INT(ps_behavior_sample(&behavior, 0.0, &sample), PS_ERR_STATE);
    ps_behavior_free(&behavior);
    ps_behavior_free(NULL);
    PS_ASSERT_EQ_INT(ps_behavior_config_init(NULL), PS_ERR_INVALID_ARG);
    PS_ASSERT_EQ_INT(ps_behavior_init(NULL, PS_BEHAVIOR_CONSTANT),
                     PS_ERR_INVALID_ARG);
    return 0;
}

static int test_scripted_behavior(void) {
    static const double samples[] = {10.0, 20.0, 30.0};
    ps_behavior_t behavior;
    double value;

    PS_ASSERT_EQ_INT(ps_behavior_script_init(&behavior, samples, 3, 1.0,
                                             0, 0),
                     PS_OK);
    PS_ASSERT_EQ_INT(ps_behavior_sample(&behavior, 0.0, &value), PS_OK);
    PS_ASSERT(fabs(value - 10.0) < 1e-12);
    PS_ASSERT_EQ_INT(ps_behavior_sample(&behavior, 2.0, &value), PS_OK);
    PS_ASSERT(fabs(value - 30.0) < 1e-12);
    PS_ASSERT_EQ_INT(ps_behavior_sample(&behavior, 99.0, &value), PS_OK);
    PS_ASSERT(fabs(value - 30.0) < 1e-12);
    PS_ASSERT_EQ_INT(ps_behavior_sample(&behavior, -5.0, &value), PS_OK);
    PS_ASSERT(fabs(value - 10.0) < 1e-12);

    PS_ASSERT_EQ_INT(ps_behavior_script_init(&behavior, samples, 3, 1.0,
                                             1, 1),
                     PS_OK);
    PS_ASSERT_EQ_INT(ps_behavior_sample(&behavior, 3.5, &value), PS_OK);
    PS_ASSERT(fabs(value - 15.0) < 1e-12);
    PS_ASSERT_EQ_INT(ps_behavior_sample(&behavior, 4.0, &value), PS_OK);
    PS_ASSERT(fabs(value - 20.0) < 1e-12);
    ps_behavior_free(&behavior);
    PS_ASSERT_EQ_INT(ps_behavior_sample(&behavior, 0.0, &value), PS_ERR_STATE);

    PS_ASSERT_EQ_INT(ps_behavior_script_init(&behavior, samples, 3, 0.0,
                                             0, 0),
                     PS_ERR_INVALID_ARG);
    PS_ASSERT_EQ_INT(ps_behavior_script_init(&behavior, NULL, 0, 1.0,
                                             0, 0),
                     PS_ERR_INVALID_ARG);
    PS_ASSERT_EQ_INT(ps_behavior_script_load(&behavior,
                                             "specs/malformed_script.json",
                                             1.0, 0, 0),
                     PS_ERR_PARSE);
    ps_behavior_free(&behavior);
    ps_behavior_free(NULL);
    return 0;
}

static ps_err_t set_device_state_for_test(ps_device_state_machine_t *machine,
                                          ps_device_state_t state) {
    ps_err_t err = ps_device_state_init(machine);
    if (err != PS_OK || state == PS_DEVICE_STATE_INIT) {
        return err;
    }

    if (state == PS_DEVICE_STATE_FAILED) {
        return ps_device_state_transition(machine, PS_DEVICE_STATE_FAILED);
    }

    err = ps_device_state_transition(machine, PS_DEVICE_STATE_READY);
    if (err != PS_OK || state == PS_DEVICE_STATE_READY) {
        return err;
    }
    return ps_device_state_transition(machine, PS_DEVICE_STATE_DEGRADED);
}

static int test_pulse_event_loss(void) {
    ps_fault_t pulse;
    ps_fault_t event;
    ps_prng_t rng;
    int dropped;
    uint64_t delivery_ns;

    PS_ASSERT_EQ_INT(ps_fault_init(&pulse, PS_FAULT_PULSE_DROP), PS_OK);
    PS_ASSERT_EQ_INT(ps_fault_init(&event, PS_FAULT_EVENT_DROP), PS_OK);
    pulse.active = 1;
    pulse.probability = 1.0;
    pulse.delay_ns = 25U;
    event.active = 1;
    event.probability = 0.0;
    ps_prng_seed(&rng, 123U);

    PS_ASSERT_EQ_INT(ps_fault_drop_evaluate(&pulse, &rng, &dropped), PS_OK);
    PS_ASSERT(dropped);
    PS_ASSERT_EQ_INT((int)pulse.dropped_count, 1);
    PS_ASSERT_EQ_INT(ps_fault_drop_evaluate(&event, &rng, &dropped), PS_OK);
    PS_ASSERT(!dropped);
    PS_ASSERT_EQ_INT((int)event.delivered_count, 1);

    pulse.probability = 0.0;
    PS_ASSERT_EQ_INT(ps_fault_pulse_evaluate(&pulse, &rng, 100U,
                                             &delivery_ns, &dropped),
                     PS_OK);
    PS_ASSERT(!dropped);
    PS_ASSERT_EQ_INT((int)delivery_ns, 125);

    pulse.probability = 1.0;
    PS_ASSERT_EQ_INT(ps_fault_pulse_evaluate(&pulse, &rng, 100U,
                                             &delivery_ns, &dropped),
                     PS_OK);
    PS_ASSERT(dropped);
    PS_ASSERT_EQ_INT((int)delivery_ns, 0);

    PS_ASSERT_EQ_INT(ps_fault_drop_evaluate(NULL, &rng, &dropped),
                     PS_ERR_INVALID_ARG);
    PS_ASSERT_EQ_INT(ps_fault_drop_evaluate(&pulse, NULL, &dropped),
                     PS_ERR_INVALID_ARG);
    pulse.probability = 2.0;
    PS_ASSERT_EQ_INT(ps_fault_drop_evaluate(&pulse, &rng, &dropped),
                     PS_ERR_INVALID_ARG);
    pulse.probability = 0.5;
    pulse.probability = 0.0;
    pulse.delay_ns = 1U;
    PS_ASSERT_EQ_INT(ps_fault_pulse_evaluate(&pulse, &rng, UINT64_MAX,
                                             &delivery_ns, &dropped),
                     PS_ERR_INVALID_ARG);
    return 0;
}

static int test_device_disappear_reappear(void) {
    ps_device_presence_t presence;
    ps_device_state_machine_t machine;
    ps_device_state_t state;

    PS_ASSERT_EQ_INT(ps_device_presence_init(&presence), PS_OK);
    PS_ASSERT(presence.visible);
    PS_ASSERT_EQ_INT(ps_device_presence_check(&presence), PS_OK);
    PS_ASSERT_EQ_INT(ps_device_state_init(&machine), PS_OK);
    PS_ASSERT_EQ_INT(ps_device_state_transition(&machine,
                                                PS_DEVICE_STATE_READY),
                     PS_OK);
    PS_ASSERT_EQ_INT(ps_device_presence_disappear(&presence, &machine),
                     PS_OK);
    PS_ASSERT(!presence.visible);
    PS_ASSERT_EQ_INT(ps_device_presence_check(&presence),
                     PS_ERR_NOT_FOUND);
    PS_ASSERT_EQ_INT(ps_device_state_get(&machine, &state), PS_OK);
    PS_ASSERT_EQ_INT(state, PS_DEVICE_STATE_FAILED);
    PS_ASSERT_EQ_INT(ps_device_presence_reappear(&presence, &machine),
                     PS_OK);
    PS_ASSERT(presence.visible);
    PS_ASSERT_EQ_INT(ps_device_presence_check(&presence), PS_OK);
    PS_ASSERT_EQ_INT(ps_device_state_get(&machine, &state), PS_OK);
    PS_ASSERT_EQ_INT(state, PS_DEVICE_STATE_READY);

    PS_ASSERT_EQ_INT(ps_device_presence_init(NULL), PS_ERR_INVALID_ARG);
    PS_ASSERT_EQ_INT(ps_device_presence_disappear(NULL, &machine),
                     PS_ERR_INVALID_ARG);
    PS_ASSERT_EQ_INT(ps_device_presence_reappear(&presence, NULL),
                     PS_ERR_INVALID_ARG);
    PS_ASSERT_EQ_INT(ps_device_presence_check(NULL),
                     PS_ERR_INVALID_ARG);
    return 0;
}

static int test_device_state_machine(void) {
    static const ps_device_state_t states[] = {
        PS_DEVICE_STATE_INIT,
        PS_DEVICE_STATE_READY,
        PS_DEVICE_STATE_DEGRADED,
        PS_DEVICE_STATE_FAILED,
    };
    static const int allowed[4][4] = {
        {1, 1, 0, 1},
        {0, 1, 1, 1},
        {0, 1, 1, 1},
        {1, 0, 0, 1},
    };
    ps_device_state_machine_t machine;
    ps_device_state_t actual;
    size_t from;
    size_t to;

    PS_ASSERT_EQ_INT(ps_device_state_init(&machine), PS_OK);
    PS_ASSERT_EQ_INT(ps_device_state_get(&machine, &actual), PS_OK);
    PS_ASSERT_EQ_INT(actual, PS_DEVICE_STATE_INIT);
    PS_ASSERT(strcmp(ps_device_state_str(PS_DEVICE_STATE_INIT), "init") == 0);
    PS_ASSERT(strcmp(ps_device_state_str(PS_DEVICE_STATE_READY), "ready") == 0);
    PS_ASSERT(strcmp(ps_device_state_str(PS_DEVICE_STATE_DEGRADED), "degraded") == 0);
    PS_ASSERT(strcmp(ps_device_state_str(PS_DEVICE_STATE_FAILED), "failed") == 0);
    PS_ASSERT(strcmp(ps_device_state_str((ps_device_state_t)-1), "unknown") == 0);

    for (from = 0; from < sizeof(states) / sizeof(states[0]); from++) {
        for (to = 0; to < sizeof(states) / sizeof(states[0]); to++) {
            ps_device_state_t expected_state;
            ps_err_t expected_err = allowed[from][to] ? PS_OK : PS_ERR_STATE;

            PS_ASSERT_EQ_INT(set_device_state_for_test(&machine, states[from]),
                             PS_OK);
            PS_ASSERT_EQ_INT(ps_device_state_transition(&machine, states[to]),
                             expected_err);
            expected_state = allowed[from][to] ? states[to] : states[from];
            PS_ASSERT_EQ_INT(ps_device_state_get(&machine, &actual), PS_OK);
            PS_ASSERT_EQ_INT(actual, expected_state);
        }
    }

    PS_ASSERT_EQ_INT(set_device_state_for_test(&machine, PS_DEVICE_STATE_FAILED),
                     PS_OK);
    PS_ASSERT_EQ_INT(ps_device_state_reset(&machine), PS_OK);
    PS_ASSERT_EQ_INT(ps_device_state_get(&machine, &actual), PS_OK);
    PS_ASSERT_EQ_INT(actual, PS_DEVICE_STATE_INIT);
    PS_ASSERT_EQ_INT(ps_device_state_reset(NULL), PS_ERR_INVALID_ARG);
    PS_ASSERT_EQ_INT(ps_device_state_transition(&machine,
                                                (ps_device_state_t)99),
                     PS_ERR_INVALID_ARG);
    return 0;
}

static int test_spec_load_examples(void) {
    typedef struct {
        const char *filename;
        const char *name;
        const char *path;
        ps_device_kind_t kind;
        int update_rate_hz;
        const char *behavior;
        double amplitude;
        double frequency_hz;
        double offset;
        double period_sec;
    } example_spec_t;
    static const example_spec_t examples[] = {
        {"specs/example_imu.json", "example_imu", "/dev/imu0",
         PS_DEVICE_KIND_RESMGR, 100, NULL, 1.0, 1.0, 0.0, 1.0},
        {"specs/imu.json", "imu_sensor", "/dev/imu0", PS_DEVICE_KIND_RESMGR,
         100, "sine", 1.5, 2.0, 0.0, 1.0},
        {"specs/temp_sensor.json", "temperature_sensor", "/dev/temperature0",
         PS_DEVICE_KIND_RESMGR, 1, "ramp", 4.0, 1.0, 20.0, 60.0},
        {"specs/pressure_sensor.json", "pressure_sensor", "/dev/pressure0",
         PS_DEVICE_KIND_RESMGR, 10, "sine", 5.0, 0.25, 101.3, 4.0},
        {"specs/virtual_service.json", "virtual_ipc_service", "/proxy/service",
         PS_DEVICE_KIND_IPC, 0, NULL, 1.0, 1.0, 0.0, 1.0},
    };
    size_t i;
    for (i = 0; i < sizeof(examples) / sizeof(examples[0]); i++) {
        ps_device_spec_t spec;
        ps_err_t err = ps_spec_load(examples[i].filename, &spec);
        if (err != PS_OK) {
            ps_spec_free(&spec);
            fprintf(stderr, "FAIL: ps_spec_load(%s) returned %s\n",
                    examples[i].filename, ps_err_str(err));
            return 1;
        }

        int behavior_matches =
            (examples[i].behavior == NULL && spec.behavior == NULL) ||
            (examples[i].behavior != NULL && spec.behavior != NULL &&
             strcmp(spec.behavior, examples[i].behavior) == 0);
        int matches = strcmp(spec.name, examples[i].name) == 0 &&
                      strcmp(spec.path, examples[i].path) == 0 &&
                      spec.kind == examples[i].kind &&
                      spec.update_rate_hz == examples[i].update_rate_hz &&
                      behavior_matches &&
                      fabs(spec.behavior_config.amplitude -
                           examples[i].amplitude) < 1e-12 &&
                      fabs(spec.behavior_config.frequency_hz -
                           examples[i].frequency_hz) < 1e-12 &&
                      fabs(spec.behavior_config.offset -
                           examples[i].offset) < 1e-12 &&
                      fabs(spec.behavior_config.period_sec -
                           examples[i].period_sec) < 1e-12;
        ps_spec_free(&spec);
        PS_ASSERT(matches);
    }
    return 0;
}

static int test_spec_load_missing_name(void) {
    ps_device_spec_t spec;
    /* JSON with missing "name" field */
    PS_ASSERT_EQ_INT(ps_spec_load("specs/missing_name.json", &spec), PS_ERR_SPEC_MISSING_FIELD);
    return 0;
}

static int test_spec_load_missing_path(void) {
    ps_device_spec_t spec;
    /* JSON with missing "path" field */
    PS_ASSERT_EQ_INT(ps_spec_load("specs/missing_path.json", &spec), PS_ERR_SPEC_MISSING_FIELD);
    ps_spec_free(&spec);
    return 0;
}

static int test_spec_load_invalid_kind(void) {
    ps_device_spec_t spec;
    /* JSON with invalid "kind" value */
    PS_ASSERT_EQ_INT(ps_spec_load("specs/invalid_kind.json", &spec), PS_ERR_SPEC_INVALID_KIND);
    ps_spec_free(&spec);
    return 0;
}

static int test_spec_load_negative_rate(void) {
    ps_device_spec_t spec;
    /* JSON with negative update_rate_hz */
    PS_ASSERT_EQ_INT(ps_spec_load("specs/negative_rate.json", &spec), PS_ERR_PARSE);
    ps_spec_free(&spec);
    return 0;
}

static int test_spec_load_invalid_behavior(void) {
    ps_device_spec_t spec;
    /* JSON with invalid "behavior" (not a string) */
    PS_ASSERT_EQ_INT(ps_spec_load("specs/invalid_behavior.json", &spec), PS_ERR_SPEC_INVALID_BEHAVIOR);
    ps_spec_free(&spec);
    return 0;
}

static int test_spec_load_invalid_behavior_configs(void) {
    static const char *filenames[] = {
        "specs/invalid_behavior_frequency.json",
        "specs/invalid_behavior_frequency_type.json",
        "specs/invalid_behavior_period.json",
        "specs/invalid_behavior_period_type.json",
    };
    size_t i;
    for (i = 0; i < sizeof(filenames) / sizeof(filenames[0]); i++) {
        ps_device_spec_t spec;
        PS_ASSERT_EQ_INT(ps_spec_load(filenames[i], &spec),
                         PS_ERR_SPEC_INVALID_BEHAVIOR);
        ps_spec_free(&spec);
    }
    return 0;
}

static int test_spec_load_missing_file(void) {
    ps_device_spec_t spec;
    PS_ASSERT_EQ_INT(ps_spec_load("specs/does_not_exist.json", &spec), PS_ERR_IO);
    ps_spec_free(&spec);
    return 0;
}

int test_timer_mock_clock(void);
int test_timer_cadence_and_errors(void);

static int test_scripted_spec(void) {
    ps_device_spec_t spec;
    ps_behavior_t behavior;
    double value;

    PS_ASSERT_EQ_INT(ps_spec_load("specs/scripted.json", &spec), PS_OK);
    PS_ASSERT_EQ_INT(ps_behavior_init_config(&behavior, PS_BEHAVIOR_SCRIPTED,
                                             &spec.behavior_config),
                     PS_OK);
    PS_ASSERT_EQ_INT(ps_behavior_sample(&behavior, 1.5, &value), PS_OK);
    PS_ASSERT(fabs(value - 25.0) < 1e-12);
    ps_behavior_free(&behavior);
    ps_spec_free(&spec);

    PS_ASSERT_EQ_INT(ps_spec_load("specs/invalid_scripted_behavior.json",
                                  &spec),
                     PS_ERR_SPEC_INVALID_BEHAVIOR);
    ps_spec_free(&spec);
    return 0;
}

static int test_error_partial_read_faults(void) {
    ps_fault_t fault;
    int error;
    size_t bytes;

    PS_ASSERT_EQ_INT(ps_fault_init(&fault, PS_FAULT_ERROR_CODE), PS_OK);
    fault.active = 1;
    fault.error_code = PS_FAULT_EIO;
    PS_ASSERT_EQ_INT(ps_fault_apply_io(&fault, 128U, &error, &bytes),
                     PS_OK);
    PS_ASSERT_EQ_INT(error, PS_FAULT_EIO);
    PS_ASSERT_EQ_INT((int)bytes, 0);

    fault.error_code = PS_FAULT_ETIMEDOUT;
    PS_ASSERT_EQ_INT(ps_fault_apply_io(&fault, 128U, &error, &bytes),
                     PS_OK);
    PS_ASSERT_EQ_INT(error, PS_FAULT_ETIMEDOUT);
    PS_ASSERT_EQ_INT((int)bytes, 0);

    PS_ASSERT_EQ_INT(ps_fault_init(&fault, PS_FAULT_PARTIAL_READ), PS_OK);
    fault.active = 1;
    fault.read_bytes = 17U;
    PS_ASSERT_EQ_INT(ps_fault_apply_io(&fault, 128U, &error, &bytes),
                     PS_OK);
    PS_ASSERT_EQ_INT(error, 0);
    PS_ASSERT_EQ_INT((int)bytes, 17);

    fault.read_bytes = 129U;
    PS_ASSERT_EQ_INT(ps_fault_apply_io(&fault, 128U, &error, &bytes),
                     PS_ERR_INVALID_ARG);
    PS_ASSERT_EQ_INT(ps_fault_apply_io(NULL, 128U, &error, &bytes),
                     PS_ERR_INVALID_ARG);
    PS_ASSERT_EQ_INT(ps_fault_init(&fault, PS_FAULT_ERROR_CODE), PS_OK);
    PS_ASSERT_EQ_INT(ps_fault_apply_io(&fault, 128U, &error, &bytes),
                     PS_OK);
    PS_ASSERT_EQ_INT(error, 0);
    PS_ASSERT_EQ_INT((int)bytes, 128);
    return 0;
}

static int test_delay_never_reply_faults(void) {
    ps_fault_t fault;
    int reply;
    uint64_t reply_at;

    PS_ASSERT_EQ_INT(ps_fault_init(&fault, PS_FAULT_DELAY), PS_OK);
    PS_ASSERT_EQ_INT(ps_fault_reply_schedule(&fault, 100U, 1000U,
                                             &reply, &reply_at),
                     PS_OK);
    PS_ASSERT(reply);
    PS_ASSERT_EQ_INT((int)reply_at, 100);

    fault.active = 1;
    fault.delay_ns = 250U;
    PS_ASSERT_EQ_INT(ps_fault_reply_schedule(&fault, 100U, 1000U,
                                             &reply, &reply_at),
                     PS_OK);
    PS_ASSERT(reply);
    PS_ASSERT_EQ_INT((int)reply_at, 350);

    fault.delay_ns = 1200U;
    PS_ASSERT_EQ_INT(ps_fault_reply_schedule(&fault, 100U, 1000U,
                                             &reply, &reply_at),
                     PS_OK);
    PS_ASSERT(!reply);
    PS_ASSERT_EQ_INT((int)reply_at, 1100);

    PS_ASSERT_EQ_INT(ps_fault_init(&fault, PS_FAULT_NEVER_REPLY), PS_OK);
    fault.active = 1;
    PS_ASSERT_EQ_INT(ps_fault_reply_schedule(&fault, 500U, 200U,
                                             &reply, &reply_at),
                     PS_OK);
    PS_ASSERT(!reply);
    PS_ASSERT_EQ_INT((int)reply_at, 700);

    PS_ASSERT_EQ_INT(ps_fault_reply_schedule(NULL, 0U, 0U,
                                             &reply, &reply_at),
                     PS_ERR_INVALID_ARG);
    PS_ASSERT_EQ_INT(ps_fault_reply_schedule(&fault, UINT64_MAX, 1U,
                                             &reply, &reply_at),
                     PS_ERR_INVALID_ARG);
    ps_os_mock_set_now_ns(1000U);
    PS_ASSERT_EQ_INT(ps_os_sleep_ns(125U), PS_OK);
    PS_ASSERT(ps_os_now_ns() == 1125U);
    ps_os_mock_set_now_ns(0U);
    return 0;
}

static int test_fault_model_contract(void) {
    ps_fault_t fault;
    ps_scenario_t scenario;
    static const ps_fault_kind_t kinds[] = {
        PS_FAULT_DELAY, PS_FAULT_NEVER_REPLY, PS_FAULT_ERROR_CODE,
        PS_FAULT_PARTIAL_READ, PS_FAULT_STUCK_VALUE,
        PS_FAULT_OUT_OF_RANGE, PS_FAULT_CORRUPT_VALUE,
        PS_FAULT_DISAPPEAR, PS_FAULT_REAPPEAR,
        PS_FAULT_PULSE_DROP, PS_FAULT_EVENT_DROP
    };
    size_t i;

    PS_ASSERT_EQ_INT(ps_fault_init(&fault, PS_FAULT_NONE), PS_OK);
    PS_ASSERT_EQ_INT(ps_fault_init(&fault, (ps_fault_kind_t)99),
                     PS_ERR_INVALID_ARG);
    PS_ASSERT_EQ_INT(ps_fault_init(NULL, PS_FAULT_NONE),
                     PS_ERR_INVALID_ARG);
    for (i = 0; i < sizeof(kinds) / sizeof(kinds[0]); i++) {
        PS_ASSERT_EQ_INT(ps_fault_init(&fault, kinds[i]), PS_OK);
        PS_ASSERT(strcmp(ps_fault_kind_name(kinds[i]), "unknown") != 0);
    }
    PS_ASSERT(strcmp(ps_fault_kind_name(PS_FAULT_ERRNO), "error_code") == 0);
    PS_ASSERT(strcmp(ps_fault_kind_name(PS_FAULT_SHORT_READ),
                     "partial_read") == 0);
    PS_ASSERT_EQ_INT(ps_scenario_init(&scenario, 42U), PS_OK);
    PS_ASSERT(scenario.faults == NULL);
    PS_ASSERT_EQ_INT((int)scenario.fault_count, 0);
    return 0;
}

static int test_value_faults(void) {
    ps_fault_t fault;
    ps_prng_t rng;
    double value;

    PS_ASSERT_EQ_INT(ps_fault_init(&fault, PS_FAULT_STUCK_VALUE), PS_OK);
    fault.active = 1;
    fault.stuck_value = 42.0;
    PS_ASSERT_EQ_INT(ps_fault_apply_value(&fault, 10.0, &rng, &value), PS_OK);
    PS_ASSERT(fabs(value - 42.0) < 1e-12);
    PS_ASSERT_EQ_INT(ps_fault_apply_value(&fault, 99.0, &rng, &value), PS_OK);
    PS_ASSERT(fabs(value - 42.0) < 1e-12);

    PS_ASSERT_EQ_INT(ps_fault_init(&fault, PS_FAULT_OUT_OF_RANGE), PS_OK);
    fault.active = 1;
    fault.minimum_value = -10.0;
    fault.maximum_value = 10.0;
    PS_ASSERT_EQ_INT(ps_fault_apply_value(&fault, 100.0, &rng, &value), PS_OK);
    PS_ASSERT(fabs(value - 10.0) < 1e-12);
    PS_ASSERT_EQ_INT(ps_fault_apply_value(&fault, -100.0, &rng, &value), PS_OK);
    PS_ASSERT(fabs(value - (-10.0)) < 1e-12);

    PS_ASSERT_EQ_INT(ps_fault_init(&fault, PS_FAULT_CORRUPT_VALUE), PS_OK);
    fault.active = 1;
    fault.corruption_probability = 1.0;
    ps_prng_seed(&rng, 123U);
    PS_ASSERT_EQ_INT(ps_fault_apply_value(&fault, 1.25, &rng, &value), PS_OK);
    PS_ASSERT(value != 1.25);

    PS_ASSERT_EQ_INT(ps_fault_init(&fault, PS_FAULT_STUCK_VALUE), PS_OK);
    fault.active = 0;
    PS_ASSERT_EQ_INT(ps_fault_apply_value(&fault, 7.5, &rng, &value), PS_OK);
    PS_ASSERT(fabs(value - 7.5) < 1e-12);
    PS_ASSERT_EQ_INT(ps_fault_apply_value(NULL, 1.0, &rng, &value),
                     PS_ERR_INVALID_ARG);
    PS_ASSERT_EQ_INT(ps_fault_init(NULL, PS_FAULT_STUCK_VALUE),
                     PS_ERR_INVALID_ARG);
    return 0;
}

static int test_fault_trigger_engine(void) {
    ps_fault_t fault;
    ps_fault_trigger_t trigger;
    ps_device_state_machine_t machine;
    ps_prng_t rng;
    ps_device_state_t state;

    fault.kind = PS_FAULT_DELAY;
    fault.active = 0;
    PS_ASSERT_EQ_INT(ps_device_state_init(&machine), PS_OK);
    PS_ASSERT_EQ_INT(ps_device_state_transition(&machine,
                                                PS_DEVICE_STATE_READY),
                     PS_OK);
    PS_ASSERT_EQ_INT(ps_fault_trigger_init(&trigger, &fault), PS_OK);
    trigger.start_ns = 100U;
    trigger.end_ns = 200U;
    trigger.call_start = 2U;
    trigger.call_end = 2U;
    trigger.state_match_enabled = 1;
    trigger.state = PS_DEVICE_STATE_READY;
    trigger.target_state = PS_DEVICE_STATE_DEGRADED;

    PS_ASSERT_EQ_INT(ps_fault_trigger_evaluate(&trigger, &machine, 100U, NULL),
                     PS_OK);
    PS_ASSERT(!fault.active);
    PS_ASSERT_EQ_INT(ps_fault_trigger_evaluate(&trigger, &machine, 150U, NULL),
                     PS_OK);
    PS_ASSERT(fault.active);
    PS_ASSERT(trigger.fired);
    PS_ASSERT_EQ_INT(ps_device_state_get(&machine, &state), PS_OK);
    PS_ASSERT_EQ_INT(state, PS_DEVICE_STATE_DEGRADED);

    PS_ASSERT_EQ_INT(ps_fault_trigger_evaluate(&trigger, &machine, 201U, NULL),
                     PS_OK);
    PS_ASSERT(!fault.active);

    ps_fault_trigger_reset(&trigger);
    PS_ASSERT_EQ_INT(trigger.call_count, 0U);
    PS_ASSERT(!fault.active);

    PS_ASSERT_EQ_INT(ps_device_state_transition(&machine,
                                                PS_DEVICE_STATE_READY),
                     PS_OK);
    ps_prng_seed(&rng, 99U);
    trigger.start_ns = 0U;
    trigger.end_ns = 0U;
    trigger.call_start = 0U;
    trigger.call_end = 0U;
    trigger.state_match_enabled = 0;
    trigger.probability_enabled = 1;
    trigger.probability = 1.0;
    trigger.target_state = PS_DEVICE_STATE_READY;
    PS_ASSERT_EQ_INT(ps_fault_trigger_evaluate(&trigger, &machine, 300U, &rng),
                     PS_OK);
    PS_ASSERT(fault.active);
    trigger.probability = 0.0;
    PS_ASSERT_EQ_INT(ps_fault_trigger_evaluate(&trigger, &machine, 301U, &rng),
                     PS_OK);
    PS_ASSERT(!fault.active);

    PS_ASSERT_EQ_INT(ps_fault_trigger_init(NULL, &fault), PS_ERR_INVALID_ARG);
    PS_ASSERT_EQ_INT(ps_fault_trigger_evaluate(NULL, &machine, 0U, &rng),
                     PS_ERR_INVALID_ARG);
    ps_fault_trigger_reset(NULL);
    return 0;
}

static int test_scenario_format(void) {
    ps_scenario_t scenario;
    PS_ASSERT_EQ_INT(ps_scenario_load("scenarios/example_scenario.json",
                                      &scenario),
                     PS_OK);
    PS_ASSERT(scenario.seed == 1234U);
    PS_ASSERT(strcmp(scenario.name, "scripted_hold_check") == 0);
    PS_ASSERT(strcmp(scenario.device_ref, "specs/scripted.json") == 0);
    PS_ASSERT(scenario.duration_ns == 3000000000ULL);
    PS_ASSERT(scenario.step_ns == 10000000ULL);
    PS_ASSERT(scenario.fault_count == 1U);
    PS_ASSERT(scenario.faults[0].kind == PS_FAULT_STUCK_VALUE);
    PS_ASSERT(scenario.faults[0].start_ns == 500000000ULL);
    PS_ASSERT(scenario.faults[0].stuck_value == 42.0);
    ps_scenario_free(&scenario);

    PS_ASSERT_EQ_INT(ps_scenario_load("scenarios/invalid_scenario.json",
                                      &scenario),
                     PS_ERR_PARSE);
    ps_scenario_free(&scenario);
    PS_ASSERT_EQ_INT(ps_scenario_load(NULL, &scenario),
                     PS_ERR_INVALID_ARG);
    PS_ASSERT_EQ_INT(ps_scenario_load("specs/does_not_exist.json", &scenario),
                     PS_ERR_IO);
    ps_scenario_free(NULL);
    return 0;
}

static int test_trace_format(void) {
    ps_trace_event_t request;
    ps_trace_event_t reply;
    ps_trace_event_t fault;
    char buffer[4096];
    size_t length;

    ps_trace_reset();
    request.timestamp_ns = 100U;
    request.event_type = PS_TRACE_EVENT_REQUEST;
    request.kind = "request";
    request.value = 8U;
    reply.timestamp_ns = 125U;
    reply.event_type = PS_TRACE_EVENT_REPLY;
    reply.kind = "reply";
    reply.value = 8U;
    fault.timestamp_ns = 150U;
    fault.event_type = PS_TRACE_EVENT_FAULT;
    fault.kind = "stuck_value";
    fault.value = 42U;
    PS_ASSERT_EQ_INT(ps_trace_record(&request), PS_OK);
    PS_ASSERT_EQ_INT(ps_trace_record(&reply), PS_OK);
    PS_ASSERT_EQ_INT(ps_trace_record(&fault), PS_OK);
    PS_ASSERT_EQ_INT(ps_trace_format_jsonl(buffer, sizeof(buffer), &length),
                     PS_OK);
    PS_ASSERT(length > 0U);
    PS_ASSERT(strstr(buffer, "\"version\":1") != NULL);
    PS_ASSERT(strstr(buffer, "\"event_type\":1") != NULL);
    PS_ASSERT(strstr(buffer, "\"kind\":\"stuck_value\"") != NULL);
    PS_ASSERT_EQ_INT(ps_trace_write_jsonl("build/trace_test.jsonl"), PS_OK);

    PS_ASSERT_EQ_INT(ps_trace_format_jsonl(NULL, sizeof(buffer), &length),
                     PS_ERR_INVALID_ARG);
    PS_ASSERT_EQ_INT(ps_trace_write_jsonl(NULL), PS_ERR_INVALID_ARG);
    ps_trace_reset();
    PS_ASSERT_EQ_INT((int)ps_trace_size(), 0);
    return 0;
}

static int test_replay_behavior(void) {
    ps_device_spec_t spec;
    ps_behavior_t behavior;
    double value;
    PS_ASSERT_EQ_INT(ps_spec_load("specs/replay.json", &spec), PS_OK);
    PS_ASSERT_EQ_INT(ps_behavior_init_config(&behavior, PS_BEHAVIOR_REPLAY,
                                             &spec.behavior_config),
                     PS_OK);
    PS_ASSERT_EQ_INT(ps_behavior_sample(&behavior, 0.5, &value), PS_OK);
    PS_ASSERT(fabs(value - 10.0) < 1e-12);
    PS_ASSERT_EQ_INT(ps_behavior_sample(&behavior, 1.5, &value), PS_OK);
    PS_ASSERT(fabs(value - 20.0) < 1e-12);
    ps_behavior_free(&behavior);
    ps_spec_free(&spec);

    PS_ASSERT_EQ_INT(ps_behavior_replay_init(&behavior,
                                             "specs/malformed_replay.jsonl",
                                             0),
                     PS_ERR_PARSE);
    PS_ASSERT_EQ_INT(ps_behavior_replay_init(NULL,
                                             "specs/replay_trace.jsonl",
                                             0),
                     PS_ERR_INVALID_ARG);
    PS_ASSERT_EQ_INT(ps_behavior_replay_init(&behavior,
                                             "specs/missing_replay.jsonl",
                                             0),
                     PS_ERR_IO);
    ps_behavior_free(&behavior);
    return 0;
}

static int test_determinism(void) {
    ps_scenario_t scenario;
    ps_prng_t prng_a;
    ps_prng_t prng_b;
    ps_prng_t prng_c;
    uint64_t first_hash;
    uint64_t second_hash;
    size_t first_count;

    ps_trace_reset();
    PS_ASSERT_EQ_INT(ps_scenario_init(&scenario, 1234U), PS_OK);
    scenario.device_ref = "specs/imu.json";
    scenario.duration_ns = 100000000ULL;
    scenario.step_ns = 10000000ULL;
    PS_ASSERT_EQ_INT(ps_scenario_run(&scenario), PS_OK);
    first_count = ps_trace_size();
    first_hash = ps_trace_hash();

    ps_trace_reset();
    PS_ASSERT_EQ_INT(ps_scenario_init(&scenario, 1234U), PS_OK);
    scenario.device_ref = "specs/imu.json";
    scenario.duration_ns = 100000000ULL;
    scenario.step_ns = 10000000ULL;
    PS_ASSERT_EQ_INT(ps_scenario_run(&scenario), PS_OK);
    second_hash = ps_trace_hash();
    PS_ASSERT_EQ_INT((int)ps_trace_size(), (int)first_count);
    PS_ASSERT(first_hash == second_hash);
    {
        FILE *golden = fopen("tests/golden/determinism_hash.txt", "r");
        char line[32];
        uint64_t expected_hash;
        PS_ASSERT(golden != NULL);
        PS_ASSERT(fgets(line, sizeof(line), golden) != NULL);
        PS_ASSERT(sscanf(line, "%llx", (unsigned long long *)&expected_hash) == 1);
        fclose(golden);
        PS_ASSERT(first_hash == expected_hash);
    }

    ps_prng_seed(&prng_a, 1234U);
    ps_prng_seed(&prng_b, 1234U);
    ps_prng_seed(&prng_c, 5678U);
    PS_ASSERT(ps_prng_next_u32(&prng_a) == ps_prng_next_u32(&prng_b));
    PS_ASSERT(ps_prng_next_u32(&prng_a) != ps_prng_next_u32(&prng_c));
    PS_ASSERT(ps_trace_size() > 0U);
    return 0;
}

static int test_scenario_runner(void) {
    ps_scenario_t scenario;
    PS_ASSERT_EQ_INT(ps_scenario_init(&scenario, 1234U), PS_OK);
    scenario.device_ref = "specs/imu.json";
    scenario.duration_ns = 300000000ULL;
    scenario.step_ns = 10000000ULL;
    PS_ASSERT_EQ_INT(ps_scenario_run(&scenario), PS_OK);

    PS_ASSERT_EQ_INT(ps_scenario_init(&scenario, 1234U), PS_OK);
    PS_ASSERT_EQ_INT(ps_scenario_run(&scenario), PS_ERR_INVALID_ARG);
    PS_ASSERT_EQ_INT(ps_scenario_run(NULL), PS_ERR_INVALID_ARG);
    return 0;
}

static int test_failure_coverage_report(void) {
    ps_report_t report;
    int exercised[] = {1, 0, 1};
    FILE *fp;
    char line[256];
    PS_ASSERT_EQ_INT(ps_report_init(&report), PS_OK);
    PS_ASSERT_EQ_INT(ps_report_generate(&report, 1234U,
                                        "specs/imu.json",
                                        "scenarios/example_scenario.json",
                                        exercised, 3U),
                     PS_OK);
    PS_ASSERT_EQ_INT(report.exercised_faults, 2);
    PS_ASSERT_EQ_INT(report.trigger_count, 2);
    PS_ASSERT_EQ_INT(report.passed, 0);
    PS_ASSERT_EQ_INT(ps_report_write_json(&report,
                                          "build/failure_report.json"),
                     PS_OK);
    PS_ASSERT_EQ_INT(ps_report_write_text(&report,
                                          "build/failure_report.txt"),
                     PS_OK);
    fp = fopen("build/failure_report.json", "rb");
    PS_ASSERT(fp != NULL);
    PS_ASSERT(fgets(line, sizeof(line), fp) != NULL);
    fclose(fp);
    PS_ASSERT_EQ_INT(ps_report_write_json(NULL,
                                          "build/failure_report.json"),
                     PS_ERR_INVALID_ARG);
    PS_ASSERT_EQ_INT(ps_report_write_text(&report, NULL),
                     PS_ERR_INVALID_ARG);
    return 0;
}

static int test_ci_scenario_suite(void) {
    const char *paths[] = {
        "scenarios/example_scenario.json",
        "scenarios/invalid_scenario.json"
    };
    size_t passed;
    size_t failed;
    PS_ASSERT_EQ_INT(ps_scenario_suite_run(paths, 2U,
                                           "build/ci_suite_summary.json",
                                           &passed, &failed),
                     PS_ERR_PARSE);
    PS_ASSERT_EQ_INT((int)passed, 1);
    PS_ASSERT_EQ_INT((int)failed, 1);
    PS_ASSERT_EQ_INT(ps_scenario_suite_run(paths, 1U, NULL,
                                           &passed, &failed),
                     PS_OK);
    PS_ASSERT_EQ_INT((int)passed, 1);
    PS_ASSERT_EQ_INT((int)failed, 0);
    PS_ASSERT_EQ_INT(ps_scenario_suite_run(NULL, 0U, NULL,
                                           &passed, &failed),
                     PS_ERR_INVALID_ARG);
    return 0;
}

static int test_cli_contract(void) {
    ps_cli_options_t options;
    char *validate_argv[] = {
        "phantomstub", "validate", "specs/imu.json"
    };
    char *run_argv[] = {
        "phantomstub", "run", "scenarios/example_scenario.json",
        "--seed", "99", "--output", "build/test_trace.bin", "--ci"
    };
    char *bad_argv[] = {"phantomstub", "run"};
    char *help_argv[] = {"phantomstub", "--help"};

    PS_ASSERT_EQ_INT(ps_cli_parse(3, validate_argv, &options), PS_OK);
    PS_ASSERT_EQ_INT(options.command, PS_CLI_VALIDATE);
    PS_ASSERT(strcmp(options.path, "specs/imu.json") == 0);
    PS_ASSERT_EQ_INT(ps_cli_run(&options), 0);

    PS_ASSERT_EQ_INT(ps_cli_parse(8, run_argv, &options), PS_OK);
    PS_ASSERT_EQ_INT(options.command, PS_CLI_RUN);
    PS_ASSERT(options.seed_set);
    PS_ASSERT(options.seed == 99U);
    PS_ASSERT(options.ci);
    PS_ASSERT_EQ_INT(ps_cli_run(&options), 0);

    PS_ASSERT_EQ_INT(ps_cli_parse(2, bad_argv, &options),
                     PS_ERR_INVALID_ARG);
    PS_ASSERT_EQ_INT(ps_cli_parse(2, help_argv, &options), PS_OK);
    PS_ASSERT_EQ_INT(options.command, PS_CLI_HELP);
    PS_ASSERT_EQ_INT(ps_cli_parse(1, help_argv, NULL),
                     PS_ERR_INVALID_ARG);
    return 0;
}

static ps_err_t echo_upstream(const void *request, size_t request_size,
                              void *reply, size_t reply_capacity,
                              size_t *reply_size) {
    if (reply_capacity < request_size) {
        return PS_ERR_INVALID_ARG;
    }
    memcpy(reply, request, request_size);
    *reply_size = request_size;
    return PS_OK;
}

static int test_proxy_fault_traffic(void) {
    ps_proxy_t proxy;
    ps_proxy_faults_t faults;
    ps_prng_t rng;
    unsigned char request[] = {9U, 8U, 7U};
    unsigned char reply[16];
    size_t reply_size;

    PS_ASSERT_EQ_INT(ps_proxy_start(&proxy, "mock"), PS_OK);
    PS_ASSERT_EQ_INT(ps_proxy_faults_init(&faults), PS_OK);
    ps_trace_reset();
    ps_os_mock_set_now_ns(0U);
    ps_prng_seed(&rng, 42U);

    faults.delay.active = 1;
    faults.delay.delay_ns = 1000000U;
    PS_ASSERT_EQ_INT(ps_proxy_forward_faulted(&proxy, request,
                                              sizeof(request), reply,
                                              sizeof(reply), &reply_size,
                                              &faults, &rng, echo_upstream),
                     PS_OK);
    PS_ASSERT(ps_os_now_ns() >= 1000000U);
    PS_ASSERT(ps_trace_size() >= 3U);

    faults.delay.active = 0;
    faults.never_reply.active = 1;
    PS_ASSERT_EQ_INT(ps_proxy_forward_faulted(&proxy, request,
                                              sizeof(request), reply,
                                              sizeof(reply), &reply_size,
                                              &faults, &rng, echo_upstream),
                     PS_ERR_TIMEOUT);

    faults.never_reply.active = 0;
    faults.error_code.active = 1;
    faults.error_code.error_code = PS_FAULT_EIO;
    PS_ASSERT_EQ_INT(ps_proxy_forward_faulted(&proxy, request,
                                              sizeof(request), reply,
                                              sizeof(reply), &reply_size,
                                              &faults, &rng, echo_upstream),
                     PS_ERR_IO);

    faults.error_code.active = 0;
    faults.partial_read.active = 1;
    faults.partial_read.read_bytes = 1U;
    PS_ASSERT_EQ_INT(ps_proxy_forward_faulted(&proxy, request,
                                              sizeof(request), reply,
                                              sizeof(reply), &reply_size,
                                              &faults, &rng, echo_upstream),
                     PS_OK);
    PS_ASSERT_EQ_INT((int)reply_size, 1);

    faults.partial_read.active = 0;
    faults.corrupt_reply.active = 1;
    faults.corrupt_reply.corruption_probability = 1.0;
    PS_ASSERT_EQ_INT(ps_proxy_forward_faulted(&proxy, request,
                                              sizeof(request), reply,
                                              sizeof(reply), &reply_size,
                                              &faults, &rng, echo_upstream),
                     PS_OK);

    PS_ASSERT_EQ_INT(ps_proxy_faults_init(NULL), PS_ERR_INVALID_ARG);
    ps_proxy_stop(&proxy);
    ps_trace_reset();
    ps_os_mock_set_now_ns(0U);
    return 0;
}

static int test_proxy_forwarding(void) {
    ps_proxy_t proxy;
    unsigned char request[] = {1U, 2U, 3U, 4U};
    unsigned char reply[16];
    size_t reply_size;

    PS_ASSERT_EQ_INT(ps_proxy_start(NULL, "mock"), PS_ERR_INVALID_ARG);
    PS_ASSERT_EQ_INT(ps_proxy_start(&proxy, ""), PS_ERR_INVALID_ARG);
    PS_ASSERT_EQ_INT(ps_proxy_start(&proxy, "mock"), PS_OK);
    PS_ASSERT(proxy.active);
    PS_ASSERT_EQ_INT(ps_proxy_forward(&proxy, request, sizeof(request),
                                      reply, sizeof(reply), &reply_size,
                                      echo_upstream),
                     PS_OK);
    PS_ASSERT_EQ_INT((int)reply_size, 4);
    PS_ASSERT(memcmp(request, reply, sizeof(request)) == 0);
    PS_ASSERT_EQ_INT(ps_proxy_stop(&proxy), PS_OK);
    PS_ASSERT(!proxy.active);
    PS_ASSERT_EQ_INT(ps_proxy_forward(&proxy, request, sizeof(request),
                                      reply, sizeof(reply), &reply_size,
                                      echo_upstream),
                     PS_ERR_INVALID_ARG);
    PS_ASSERT_EQ_INT(ps_proxy_stop(NULL), PS_ERR_INVALID_ARG);
    PS_ASSERT_EQ_INT(ps_proxy_forward(NULL, request, sizeof(request),
                                      reply, sizeof(reply), &reply_size,
                                      echo_upstream),
                     PS_ERR_INVALID_ARG);
    return 0;
}

static int test_demo_target(void) {
    demo_target_t target;
    PS_ASSERT_EQ_INT(demo_target_init(&target, -100.0, 100.0,
                                      0.0, 100U),
                     0);
    PS_ASSERT_EQ_INT(demo_target_update(&target, 42.0, 10U), 0);
    PS_ASSERT_EQ_INT(target.state, DEMO_STATE_NORMAL);
    PS_ASSERT_EQ_INT(demo_target_update(&target, 500.0, 20U), 0);
    PS_ASSERT_EQ_INT(target.state, DEMO_STATE_DEGRADED);
    PS_ASSERT(fabs(demo_target_output(&target)) < 1e-12);
    PS_ASSERT_EQ_INT(demo_target_update(&target, 25.0, 30U), 0);
    PS_ASSERT_EQ_INT(target.state, DEMO_STATE_RECOVERED);
    PS_ASSERT_EQ_INT(demo_target_update(&target, 25.0, 200U), 0);
    PS_ASSERT_EQ_INT(target.state, DEMO_STATE_FAILED);
    PS_ASSERT_EQ_INT(demo_target_update(&target, 25.0, 10U), -1);
    PS_ASSERT_EQ_INT(demo_target_init(NULL, -1.0, 1.0, 0.0, 10U),
                     -1);
    PS_ASSERT_EQ_INT(demo_target_init(&target, 10.0, -10.0,
                                      0.0, 10U),
                     -1);
    return 0;
}

static int test_outcome_observer(void) {
    ps_scenario_observation_t observation;
    ps_scenario_expectation_t expectation;

    PS_ASSERT_EQ_INT(ps_scenario_outcome_classify(
                         PS_DEVICE_STATE_READY, 0, 0, 0),
                     PS_OUTCOME_RECOVERED);
    PS_ASSERT_EQ_INT(ps_scenario_outcome_classify(
                         PS_DEVICE_STATE_DEGRADED, 0, 0, 0),
                     PS_OUTCOME_DEGRADED);
    PS_ASSERT_EQ_INT(ps_scenario_outcome_classify(
                         PS_DEVICE_STATE_READY, 1, 0, 0),
                     PS_OUTCOME_CRASHED);
    PS_ASSERT_EQ_INT(ps_scenario_outcome_classify(
                         PS_DEVICE_STATE_READY, 0, 1, 0),
                     PS_OUTCOME_HUNG);
    PS_ASSERT_EQ_INT(ps_scenario_outcome_classify(
                         PS_DEVICE_STATE_READY, 0, 0, 1),
                     PS_OUTCOME_WATCHDOG_FIRED);

    PS_ASSERT_EQ_INT(ps_scenario_observe(&observation,
                                         PS_DEVICE_STATE_READY,
                                         42.0, 1, 3U, 1),
                     PS_OK);
    expectation.state = PS_DEVICE_STATE_READY;
    expectation.state_enabled = 1;
    expectation.minimum = 40.0;
    expectation.maximum = 50.0;
    expectation.value_bounds_enabled = 1;
    expectation.require_fault = 1;
    expectation.require_watchdog = 0;
    PS_ASSERT_EQ_INT(ps_scenario_verify(&observation, &expectation), PS_OK);

    expectation.require_fault = 1;
    observation.fault_observed = 0;
    PS_ASSERT_EQ_INT(ps_scenario_verify(&observation, &expectation),
                     PS_ERR_NOT_FOUND);
    expectation.require_fault = 0;
    observation.last_value = 100.0;
    PS_ASSERT_EQ_INT(ps_scenario_verify(&observation, &expectation),
                     PS_ERR_PARSE);
    PS_ASSERT_EQ_INT(ps_scenario_verify(NULL, &expectation),
                     PS_ERR_INVALID_ARG);
    PS_ASSERT_EQ_INT(ps_scenario_observe(NULL, PS_DEVICE_STATE_READY,
                                         1.0, 1, 0U, 0),
                     PS_ERR_INVALID_ARG);
    return 0;
}

static int test_resmgr_skeleton(void) {
    ps_resmgr_t mgr;
    ps_device_spec_t spec;
    PS_ASSERT_EQ_INT(ps_resmgr_init(&mgr), PS_OK);
    PS_ASSERT_EQ_INT(mgr.attached, 0);
    PS_ASSERT_EQ_INT(ps_spec_init(&spec), PS_OK);
    spec.path = "/dev/test0";
    PS_ASSERT_EQ_INT(ps_resmgr_start(&mgr, &spec), PS_OK);
    PS_ASSERT(mgr.attached);
    PS_ASSERT(mgr.dispatch_running);
    PS_ASSERT_EQ_INT(ps_resmgr_start(&mgr, &spec), PS_ERR_STATE);
    PS_ASSERT_EQ_INT(ps_resmgr_dispatch(&mgr, 3), PS_OK);
    PS_ASSERT_EQ_INT(ps_resmgr_open(&mgr), PS_OK);
    PS_ASSERT_EQ_INT(mgr.open_count, 1);
    PS_ASSERT_EQ_INT(ps_resmgr_close(&mgr), PS_OK);
    PS_ASSERT_EQ_INT(mgr.open_count, 0);
    PS_ASSERT_EQ_INT(ps_resmgr_close(&mgr), PS_ERR_STATE);
    PS_ASSERT_EQ_INT(ps_resmgr_stop(&mgr), PS_OK);
    PS_ASSERT_EQ_INT(ps_resmgr_dispatch(&mgr, 1), PS_ERR_STATE);
    PS_ASSERT_EQ_INT(ps_resmgr_init(NULL), PS_ERR_INVALID_ARG);
    PS_ASSERT_EQ_INT(ps_resmgr_start(NULL, &spec), PS_ERR_INVALID_ARG);
    PS_ASSERT_EQ_INT(ps_resmgr_start(&mgr, NULL), PS_ERR_INVALID_ARG);
    PS_ASSERT_EQ_INT(ps_resmgr_dispatch(&mgr, -1), PS_ERR_INVALID_ARG);
    return 0;
}

static int test_resmgr_read_write(void) {
    ps_resmgr_t resmgr;
    ps_device_spec_t spec;
    ps_device_presence_t presence;
    ps_device_state_machine_t state;
    ps_behavior_t behavior;
    ps_behavior_config_t config;
    ps_fault_t fault;
    unsigned char read_buffer[64];
    const unsigned char write_buffer[] = {1U, 2U, 3U, 4U};
    size_t read_size;
    size_t written_size;

    PS_ASSERT_EQ_INT(ps_resmgr_init(&resmgr), PS_OK);
    PS_ASSERT_EQ_INT(ps_device_presence_init(&presence), PS_OK);
    PS_ASSERT_EQ_INT(ps_device_state_init(&state), PS_OK);
    PS_ASSERT_EQ_INT(ps_device_state_transition(&state,
                                                PS_DEVICE_STATE_READY),
                     PS_OK);
    PS_ASSERT_EQ_INT(ps_behavior_config_init(&config), PS_OK);
    config.offset = 12.0;
    PS_ASSERT_EQ_INT(ps_behavior_init_config(&behavior,
                                             PS_BEHAVIOR_CONSTANT, &config),
                     PS_OK);
    PS_ASSERT_EQ_INT(ps_fault_init(&fault, PS_FAULT_PARTIAL_READ), PS_OK);
    PS_ASSERT_EQ_INT(ps_resmgr_read(&resmgr, &presence, &state, &behavior,
                                     &fault, 0U, read_buffer,
                                     sizeof(read_buffer), &read_size),
                     PS_ERR_STATE);

    PS_ASSERT_EQ_INT(ps_spec_init(&spec), PS_OK);
    spec.path = "/dev/test11";
    PS_ASSERT_EQ_INT(ps_resmgr_start(&resmgr, &spec), PS_OK);
    PS_ASSERT_EQ_INT(ps_resmgr_read(&resmgr, &presence, &state, &behavior,
                                     &fault, 0U, read_buffer,
                                     sizeof(read_buffer), &read_size),
                     PS_OK);
    PS_ASSERT_EQ_INT((int)read_size, 8);
    PS_ASSERT_EQ_INT(ps_resmgr_write(&resmgr, &presence, &state, 0U,
                                     write_buffer, sizeof(write_buffer),
                                     &written_size),
                     PS_OK);
    PS_ASSERT_EQ_INT((int)written_size, 4);

    fault.active = 1;
    fault.kind = PS_FAULT_PARTIAL_READ;
    fault.read_bytes = 3U;
    PS_ASSERT_EQ_INT(ps_resmgr_read(&resmgr, &presence, &state, &behavior,
                                     &fault, 0U, read_buffer,
                                     sizeof(read_buffer), &read_size),
                     PS_OK);
    PS_ASSERT_EQ_INT((int)read_size, 3);

    PS_ASSERT_EQ_INT(ps_device_presence_disappear(&presence, &state), PS_OK);
    PS_ASSERT_EQ_INT(ps_resmgr_read(&resmgr, &presence, &state, &behavior,
                                     NULL, 0U, read_buffer,
                                     sizeof(read_buffer), &read_size),
                     PS_ERR_NOT_FOUND);
    PS_ASSERT_EQ_INT(ps_resmgr_write(&resmgr, &presence, &state, 0U,
                                     write_buffer, sizeof(write_buffer),
                                     &written_size),
                     PS_ERR_NOT_FOUND);

    PS_ASSERT_EQ_INT(ps_resmgr_read(NULL, &presence, &state, &behavior,
                                     NULL, 0U, read_buffer,
                                     sizeof(read_buffer), &read_size),
                     PS_ERR_INVALID_ARG);
    ps_behavior_free(&behavior);
    ps_resmgr_stop(&resmgr);
    return 0;
}

static int test_resmgr_devctl(void) {
    ps_resmgr_devctl_table_t table;
    uint64_t payload;

    PS_ASSERT_EQ_INT(ps_resmgr_devctl_table_init(&table), PS_OK);
    PS_ASSERT_EQ_INT(table.entry_count, 0);
    PS_ASSERT_EQ_INT(ps_resmgr_devctl_register(&table, 0x1001U, 42U),
                     PS_OK);
    PS_ASSERT_EQ_INT(ps_resmgr_devctl_register(&table, 0x1002U, 99U),
                     PS_OK);
    PS_ASSERT_EQ_INT(ps_resmgr_devctl_register(&table, 0x1001U, 43U),
                     PS_OK);
    PS_ASSERT_EQ_INT(ps_resmgr_devctl_dispatch(&table, 0x1001U, &payload),
                     PS_OK);
    PS_ASSERT_EQ_INT((int)payload, 43);
    PS_ASSERT_EQ_INT(ps_resmgr_devctl_dispatch(&table, 0xFFFFU, &payload),
                     PS_ERR_NOT_FOUND);
    PS_ASSERT_EQ_INT(ps_resmgr_devctl_dispatch(NULL, 0x1001U, &payload),
                     PS_ERR_INVALID_ARG);
    PS_ASSERT_EQ_INT(ps_resmgr_devctl_register(NULL, 1U, 2U),
                     PS_ERR_INVALID_ARG);
    PS_ASSERT_EQ_INT(ps_resmgr_devctl_table_init(NULL),
                     PS_ERR_INVALID_ARG);
    ps_resmgr_devctl_table_free(&table);
    PS_ASSERT_EQ_INT(table.entry_count, 0);
    ps_resmgr_devctl_table_free(NULL);
    return 0;
}

int main(void) {
    PS_RUN_TEST(test_prng_deterministic_stub);
    PS_RUN_TEST(test_mock_os_sleep);
    PS_RUN_TEST(test_error_strings_human_readable);
    PS_RUN_TEST(test_log_level_filtering);
    PS_RUN_TEST(test_os_mock_clock);
    PS_RUN_TEST(test_os_mock_sleep_advances_time);
    PS_RUN_TEST(test_behavior_sources);
    PS_RUN_TEST(test_scripted_behavior);
    PS_RUN_TEST(test_scripted_spec);
    PS_RUN_TEST(test_value_faults);
    PS_RUN_TEST(test_device_state_machine);
    PS_RUN_TEST(test_device_disappear_reappear);
    PS_RUN_TEST(test_pulse_event_loss);
    PS_RUN_TEST(test_outcome_observer);
    PS_RUN_TEST(test_spec_load_examples);
    PS_RUN_TEST(test_spec_load_missing_name);
    PS_RUN_TEST(test_spec_load_missing_path);
    PS_RUN_TEST(test_spec_load_invalid_kind);
    PS_RUN_TEST(test_spec_load_negative_rate);
    PS_RUN_TEST(test_spec_load_invalid_behavior);
    PS_RUN_TEST(test_spec_load_invalid_behavior_configs);
    PS_RUN_TEST(test_spec_load_missing_file);
    PS_RUN_TEST(test_fault_trigger_engine);
    PS_RUN_TEST(test_scenario_format);
    PS_RUN_TEST(test_scenario_runner);
    PS_RUN_TEST(test_determinism);
    PS_RUN_TEST(test_replay_behavior);
    PS_RUN_TEST(test_trace_format);
    PS_RUN_TEST(test_timer_mock_clock);
    PS_RUN_TEST(test_timer_cadence_and_errors);
    PS_RUN_TEST(test_fault_model_contract);
    PS_RUN_TEST(test_delay_never_reply_faults);
    PS_RUN_TEST(test_error_partial_read_faults);
    PS_RUN_TEST(test_cli_contract);
    PS_RUN_TEST(test_failure_coverage_report);
    PS_RUN_TEST(test_ci_scenario_suite);
    PS_RUN_TEST(test_proxy_forwarding);
    PS_RUN_TEST(test_proxy_fault_traffic);
    PS_RUN_TEST(test_demo_target);
    PS_RUN_TEST(test_resmgr_skeleton);
    PS_RUN_TEST(test_resmgr_read_write);
    PS_RUN_TEST(test_resmgr_devctl);
    PS_TEST_SUMMARY();
}
