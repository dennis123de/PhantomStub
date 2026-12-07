#ifndef PHANTOMSTUB_TEST_HARNESS_H
#define PHANTOMSTUB_TEST_HARNESS_H

#include <stdio.h>

static int ps_tests_run = 0;
static int ps_tests_failed = 0;

#define PS_ASSERT(cond)                                                       \
    do {                                                                      \
        if (!(cond)) {                                                        \
            fprintf(stderr, "FAIL: %s:%d: %s\n", __FILE__, __LINE__, #cond);  \
            return 1;                                                         \
        }                                                                     \
    } while (0)

#define PS_ASSERT_EQ_INT(a, b)                                                \
    do {                                                                      \
        long long ps_a = (long long)(a);                                      \
        long long ps_b = (long long)(b);                                      \
        if (ps_a != ps_b) {                                                   \
            fprintf(stderr, "FAIL: %s:%d: %lld != %lld\n",                    \
                    __FILE__, __LINE__, ps_a, ps_b);                          \
            return 1;                                                         \
        }                                                                     \
    } while (0)

#define PS_RUN_TEST(fn)                                                       \
    do {                                                                      \
        ps_tests_run++;                                                       \
        if ((fn)() != 0) {                                                    \
            ps_tests_failed++;                                                \
        } else {                                                              \
            printf("PASS: %s\n", #fn);                                        \
        }                                                                     \
    } while (0)

#define PS_TEST_SUMMARY()                                                     \
    do {                                                                      \
        printf("Tests: %d run, %d failed\n", ps_tests_run, ps_tests_failed);  \
        return (ps_tests_failed == 0) ? 0 : 1;                                \
    } while (0)

#endif /* PHANTOMSTUB_TEST_HARNESS_H */
