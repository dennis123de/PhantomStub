#include "phantomstub/prng.h"
#include <stddef.h>

void ps_prng_seed(ps_prng_t *rng, uint64_t seed) {
    if (rng == NULL) {
        return;
    }
    rng->state = (seed != 0U) ? seed : 0x9e3779b97f4a7c15ULL;
}

uint32_t ps_prng_next_u32(ps_prng_t *rng) {
    uint64_t x;
    if (rng == NULL) {
        return 0U;
    }
    /* xorshift64* stub */
    x = rng->state;
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    rng->state = x;
    return (uint32_t)((x * 0x2545F4914F6CDD1DULL) >> 32);
}

uint64_t ps_prng_next_u64(ps_prng_t *rng) {
    uint64_t x;
    if (rng == NULL) {
        return 0U;
    }
    x = rng->state;
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    rng->state = x;
    return x * 0x2545F4914F6CDD1DULL;
}

int32_t ps_prng_next_int(ps_prng_t *rng, int32_t minimum, int32_t maximum) {
    uint32_t value;
    uint64_t span;
    if (rng == NULL || minimum > maximum) {
        return 0;
    }
    if (minimum == maximum) {
        return minimum;
    }
    span = (uint64_t)((int64_t)maximum - (int64_t)minimum) + 1ULL;
    value = ps_prng_next_u32(rng);
    return (int32_t)((int64_t)minimum +
                     (int64_t)((uint64_t)value % span));
}

float ps_prng_next_float(ps_prng_t *rng) {
    return (float)((double)ps_prng_next_u32(rng) / 4294967296.0);
}

double ps_prng_next_unit(ps_prng_t *rng) {
    return (double)ps_prng_next_u32(rng) / 4294967296.0;
}

double ps_prng_next_normal(ps_prng_t *rng) {
    double sum = 0.0;
    int i;
    for (i = 0; i < 12; i++) {
        sum += ps_prng_next_unit(rng);
    }
    return sum - 6.0;
}
