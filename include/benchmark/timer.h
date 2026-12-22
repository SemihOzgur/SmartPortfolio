#ifndef SMARTPORTFOLIO_BENCHMARK_TIMER_H
#define SMARTPORTFOLIO_BENCHMARK_TIMER_H

#include <stdint.h>

typedef struct {
    uint64_t start_ns;
    uint64_t end_ns;
} SpTimer;

/* Monotonic high-resolution clock compatible with macOS and Linux. */
uint64_t sp_timer_now_ns(void);
void     sp_timer_start(SpTimer *timer);
void     sp_timer_stop(SpTimer *timer);
double   sp_timer_elapsed_us(const SpTimer *timer);
double   sp_timer_elapsed_ms(const SpTimer *timer);

#endif /* SMARTPORTFOLIO_BENCHMARK_TIMER_H */
