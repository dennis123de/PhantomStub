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

int main(void) {
    PS_RUN_TEST(test_prng_deterministic_stub);
    PS_RUN_TEST(test_mock_os_sleep);
    PS_RUN_TEST(test_error_strings_human_readable);
    PS_RUN_TEST(test_log_level_filtering);
    PS_RUN_TEST(test_os_mock_clock);
    PS_RUN_TEST(test_os_mock_sleep_advances_time);
    PS_TEST_SUMMARY();
}
