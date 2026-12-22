#ifndef SMARTPORTFOLIO_DATA_PRNG_H
#define SMARTPORTFOLIO_DATA_PRNG_H

#include <stdint.h>

/* Deterministic Xoshiro256** PRNG for 100% reproducible datasets and benchmarks. */
typedef struct {
    uint64_t s[4];
} SpRng;

void     sp_rng_seed(SpRng *rng, uint64_t seed);
uint64_t sp_rng_next_u64(SpRng *rng);
double   sp_rng_next_double(SpRng *rng); /* [0.0, 1.0) */
double   sp_rng_range_double(SpRng *rng, double min_val, double max_val);
uint64_t sp_rng_range_u64(SpRng *rng, uint64_t min_val, uint64_t max_val);

#endif /* SMARTPORTFOLIO_DATA_PRNG_H */
