#include "data/prng.h"

static uint64_t splitmix64(uint64_t *x) {
    uint64_t z = (*x += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

static inline uint64_t rotl(uint64_t x, int k) {
    return (x << k) | (x >> (64 - k));
}

void sp_rng_seed(SpRng *rng, uint64_t seed) {
    if (!rng) {
        return;
    }
    uint64_t x = seed ^ 0xA5A5A5A55A5A5A5AULL;
    rng->s[0] = splitmix64(&x);
    rng->s[1] = splitmix64(&x);
    rng->s[2] = splitmix64(&x);
    rng->s[3] = splitmix64(&x);
}

uint64_t sp_rng_next_u64(SpRng *rng) {
    const uint64_t result = rotl(rng->s[1] * 5ULL, 7) * 9ULL;
    const uint64_t t = rng->s[1] << 17;

    rng->s[2] ^= rng->s[0];
    rng->s[3] ^= rng->s[1];
    rng->s[1] ^= rng->s[2];
    rng->s[0] ^= rng->s[3];

    rng->s[2] ^= t;
    rng->s[3] = rotl(rng->s[3], 45);

    return result;
}

double sp_rng_next_double(SpRng *rng) {
    /* 53-bit uniform double in [0, 1) */
    return (double)(sp_rng_next_u64(rng) >> 11) * (1.0 / 9007199254740992.0);
}

double sp_rng_range_double(SpRng *rng, double min_val, double max_val) {
    if (max_val <= min_val) {
        return min_val;
    }
    return min_val + sp_rng_next_double(rng) * (max_val - min_val);
}

uint64_t sp_rng_range_u64(SpRng *rng, uint64_t min_val, uint64_t max_val) {
    if (max_val <= min_val) {
        return min_val;
    }
    uint64_t span = max_val - min_val + 1ULL;
    return min_val + (sp_rng_next_u64(rng) % span);
}
