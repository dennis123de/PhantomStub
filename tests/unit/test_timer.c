#include <math.h>
#include "phantomstub/phantomstub.h"

#define PS_ASSERT(expression) \
    do { if (!(expression)) { return 1; } } while (0)
#define PS_ASSERT_EQ_INT(actual, expected) \
    do { if ((actual) != (expected)) { return 1; } } while (0)

int test_timer_mock_clock(void) {
    ps_behavior_config_t config;
    ps_behavior_t behavior;
    ps_device_state_machine_t state;
    ps_behavior_timer_t timer;
    double value;
    int updated;

    ps_os_mock_set_now_ns(0U);
    PS_ASSERT_EQ_INT(ps_behavior_config_init(&config), PS_OK);
    config.offset = 0.0;
    config.amplitude = 10.0;
    config.period_sec = 10.0;
    PS_ASSERT_EQ_INT(ps_behavior_init_config(&behavior,
                                             PS_BEHAVIOR_RAMP, &config),
                     PS_OK);
    PS_ASSERT_EQ_INT(ps_device_state_init(&state), PS_OK);
    PS_ASSERT_EQ_INT(ps_device_state_transition(&state,
                                                PS_DEVICE_STATE_READY),
                     PS_OK);
    PS_ASSERT_EQ_INT(ps_behavior_timer_init(&timer, &behavior, &state, 10U),
                     PS_OK);

    PS_ASSERT_EQ_INT(ps_behavior_timer_update(&timer, &value, &updated),
                     PS_OK);
    PS_ASSERT(updated);
    PS_ASSERT(fabs(value) < 1e-12);

    ps_os_mock_set_now_ns(99000000ULL);
    PS_ASSERT_EQ_INT(ps_behavior_timer_update(&timer, &value, &updated),
                     PS_OK);
    PS_ASSERT(!updated);
    PS_ASSERT(fabs(value) < 1e-12);

    ps_os_mock_set_now_ns(100000000ULL);
    PS_ASSERT_EQ_INT(ps_behavior_timer_update(&timer, &value, &updated),
                     PS_OK);
    PS_ASSERT(updated);
    PS_ASSERT(fabs(value - 0.1) < 1e-12);

    ps_os_sleep_ms(100U);
    PS_ASSERT_EQ_INT(ps_behavior_timer_update(&timer, &value, &updated),
                     PS_OK);
    PS_ASSERT(updated);
    PS_ASSERT(fabs(value - 0.2) < 1e-12);

    ps_behavior_timer_reset(&timer);
    PS_ASSERT_EQ_INT(ps_behavior_timer_update(&timer, &value, &updated),
                     PS_OK);
    PS_ASSERT(updated);
    PS_ASSERT(fabs(value) < 1e-12);

    ps_behavior_free(&behavior);
    return 0;
}

int test_timer_cadence_and_errors(void) {
    ps_behavior_config_t config;
    ps_behavior_t behavior;
    ps_device_state_machine_t state;
    ps_behavior_timer_t timer;
    double value;
    int updated;

    ps_os_mock_set_now_ns(5000000000ULL);
    PS_ASSERT_EQ_INT(ps_behavior_config_init(&config), PS_OK);
    PS_ASSERT_EQ_INT(ps_behavior_init_config(&behavior,
                                             PS_BEHAVIOR_CONSTANT, &config),
                     PS_OK);
    PS_ASSERT_EQ_INT(ps_device_state_init(&state), PS_OK);

    PS_ASSERT_EQ_INT(ps_behavior_timer_init(NULL, &behavior, &state, 10U),
                     PS_ERR_INVALID_ARG);
    PS_ASSERT_EQ_INT(ps_behavior_timer_init(&timer, NULL, &state, 10U),
                     PS_ERR_INVALID_ARG);
    PS_ASSERT_EQ_INT(ps_behavior_timer_init(&timer, &behavior, &state, 0U),
                     PS_ERR_INVALID_ARG);
    PS_ASSERT_EQ_INT(ps_behavior_timer_init(&timer, &behavior, &state, 100U),
                     PS_OK);
    PS_ASSERT_EQ_INT(ps_behavior_timer_update(&timer, &value, &updated),
                     PS_ERR_STATE);

    PS_ASSERT_EQ_INT(ps_device_state_transition(&state,
                                                PS_DEVICE_STATE_READY),
                     PS_OK);
    PS_ASSERT_EQ_INT(ps_behavior_timer_update(&timer, &value, &updated),
                     PS_OK);
    PS_ASSERT(updated);

    ps_os_mock_set_now_ns(ps_os_now_ns() + 9000000ULL);
    PS_ASSERT_EQ_INT(ps_behavior_timer_update(&timer, &value, &updated),
                     PS_OK);
    PS_ASSERT(!updated);

    ps_os_mock_set_now_ns(ps_os_now_ns() + 1000000ULL);
    PS_ASSERT_EQ_INT(ps_behavior_timer_update(&timer, &value, &updated),
                     PS_OK);
    PS_ASSERT(updated);

    PS_ASSERT_EQ_INT(ps_behavior_timer_update(NULL, &value, &updated),
                     PS_ERR_INVALID_ARG);
    PS_ASSERT_EQ_INT(ps_behavior_timer_update(&timer, NULL, &updated),
                     PS_ERR_INVALID_ARG);
    PS_ASSERT_EQ_INT(ps_behavior_timer_update(&timer, &value, NULL),
                     PS_ERR_INVALID_ARG);

    ps_os_mock_set_now_ns(0U);
    PS_ASSERT_EQ_INT(ps_behavior_timer_update(&timer, &value, &updated),
                     PS_ERR_INVALID_ARG);

    ps_behavior_free(&behavior);
    ps_behavior_timer_reset(NULL);
    return 0;
}

