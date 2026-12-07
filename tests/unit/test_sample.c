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

int main(void) {
    PS_RUN_TEST(test_prng_deterministic_stub);
    PS_RUN_TEST(test_mock_os_sleep);
    PS_TEST_SUMMARY();
}
