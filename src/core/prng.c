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

double ps_prng_next_unit(ps_prng_t *rng) {
    return (double)ps_prng_next_u32(rng) / 4294967296.0;
}
