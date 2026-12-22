#define _POSIX_C_SOURCE 200809L
#include "benchmark/timer.h"
#include <time.h>

uint64_t sp_timer_now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
}

void sp_timer_start(SpTimer *timer) {
    if (!timer) {
        return;
    }
    timer->start_ns = sp_timer_now_ns();
    timer->end_ns = timer->start_ns;
}

void sp_timer_stop(SpTimer *timer) {
    if (!timer) {
        return;
    }
    timer->end_ns = sp_timer_now_ns();
}

double sp_timer_elapsed_us(const SpTimer *timer) {
    if (!timer || timer->end_ns < timer->start_ns) {
        return 0.0;
    }
    return (double)(timer->end_ns - timer->start_ns) / 1000.0;
}

double sp_timer_elapsed_ms(const SpTimer *timer) {
    if (!timer || timer->end_ns < timer->start_ns) {
        return 0.0;
    }
    return (double)(timer->end_ns - timer->start_ns) / 1000000.0;
}
