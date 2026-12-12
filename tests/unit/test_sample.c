#include <string.h>
#include "test_harness.h"
#include "phantomstub/phantomstub.h"

static int test_prng_deterministic_stub(void) {
    ps_prng_t a;
    ps_prng_t b;
    ps_prng_seed(&a, 42U);
    ps_prng_seed(&b, 42U);
    PS_ASSERT(ps_prng_next_u32(&a) == ps_prng_next_u32(&b));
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
    } example_spec_t;
    static const example_spec_t examples[] = {
        {"specs/example_imu.json", "example_imu", "/dev/imu0",
         PS_DEVICE_KIND_RESMGR, 100, NULL},
        {"specs/imu.json", "imu_sensor", "/dev/imu0", PS_DEVICE_KIND_RESMGR,
         100, "sine"},
        {"specs/temp_sensor.json", "temperature_sensor", "/dev/temperature0",
         PS_DEVICE_KIND_RESMGR, 1, "ramp"},
        {"specs/pressure_sensor.json", "pressure_sensor", "/dev/pressure0",
         PS_DEVICE_KIND_RESMGR, 10, "sine"},
        {"specs/virtual_service.json", "virtual_ipc_service", "/proxy/service",
         PS_DEVICE_KIND_IPC, 0, NULL},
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
                      behavior_matches;
        ps_spec_free(&spec);
        PS_ASSERT(matches);
    }
    return 0;
}

static int test_spec_load_missing_name(void) {
    ps_device_spec_t spec;
    /* JSON with missing "name" field */
    PS_ASSERT_EQ_INT(ps_spec_load("specs/missing_name.json", &spec), PS_ERR_SPEC_MISSING_FIELD);
    ps_spec_free(&spec);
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

static int test_spec_load_missing_file(void) {
    ps_device_spec_t spec;
    PS_ASSERT_EQ_INT(ps_spec_load("specs/does_not_exist.json", &spec), PS_ERR_IO);
    ps_spec_free(&spec);
    return 0;
}

int main(void) {
    PS_RUN_TEST(test_prng_deterministic_stub);
    PS_RUN_TEST(test_mock_os_sleep);
    PS_RUN_TEST(test_error_strings_human_readable);
    PS_RUN_TEST(test_log_level_filtering);
    PS_RUN_TEST(test_os_mock_clock);
    PS_RUN_TEST(test_os_mock_sleep_advances_time);
    PS_RUN_TEST(test_device_state_machine);
    PS_RUN_TEST(test_spec_load_examples);
    PS_RUN_TEST(test_spec_load_missing_name);
    PS_RUN_TEST(test_spec_load_missing_path);
    PS_RUN_TEST(test_spec_load_invalid_kind);
    PS_RUN_TEST(test_spec_load_negative_rate);
    PS_RUN_TEST(test_spec_load_invalid_behavior);
    PS_RUN_TEST(test_spec_load_missing_file);
    PS_TEST_SUMMARY();
}
