#ifndef PHANTOMSTUB_PRNG_H
#define PHANTOMSTUB_PRNG_H

#include <stdint.h>

typedef struct {
    uint64_t state;
} ps_prng_t;

void ps_prng_seed(ps_prng_t *rng, uint64_t seed);
uint32_t ps_prng_next_u32(ps_prng_t *rng);
double ps_prng_next_unit(ps_prng_t *rng);

#endif /* PHANTOMSTUB_PRNG_H */
