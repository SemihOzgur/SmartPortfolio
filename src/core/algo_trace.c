#include "core/algo_trace.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool sp_tracer_init(AlgoTracer *tracer, size_t max_limit) {
    if (!tracer) {
        return false;
    }
    memset(tracer, 0, sizeof(*tracer));
    tracer->max_limit = (max_limit == 0) ? 4096 : max_limit;
    size_t init_cap = (tracer->max_limit < 128) ? tracer->max_limit : 128;
    tracer->steps = (AlgoStep *)calloc(init_cap, sizeof(AlgoStep));
    if (!tracer->steps) {
        return false;
    }
    tracer->capacity = init_cap;
    return true;
}

void sp_tracer_reset(AlgoTracer *tracer) {
    if (!tracer) {
        return;
    }
    tracer->count = 0;
    tracer->truncated = false;
}

void sp_tracer_free(AlgoTracer *tracer) {
    if (!tracer) {
        return;
    }
    free(tracer->steps);
    memset(tracer, 0, sizeof(*tracer));
}

void sp_tracer_push(AlgoTracer *tracer,
                    AlgoStepType type,
                    int64_t a,
                    int64_t b,
                    int64_t c,
                    double v1,
                    double v2,
                    double v3,
                    bool flag,
                    const char *fmt,
                    ...) {
    if (!tracer || !tracer->steps) {
        return;
    }
    if (tracer->count >= tracer->max_limit) {
        tracer->truncated = true;
        return;
    }
    if (tracer->count >= tracer->capacity) {
        size_t new_cap = tracer->capacity * 2;
        if (new_cap > tracer->max_limit) {
            new_cap = tracer->max_limit;
        }
        AlgoStep *resized = (AlgoStep *)realloc(tracer->steps, new_cap * sizeof(AlgoStep));
        if (!resized) {
            tracer->truncated = true;
            return;
        }
        tracer->steps = resized;
        tracer->capacity = new_cap;
    }
    AlgoStep *st = &tracer->steps[tracer->count++];
    st->type = type;
    st->a = a;
    st->b = b;
    st->c = c;
    st->v1 = v1;
    st->v2 = v2;
    st->v3 = v3;
    st->flag = flag;
    if (fmt) {
        va_list ap;
        va_start(ap, fmt);
        vsnprintf(st->note, sizeof(st->note), fmt, ap);
        va_end(ap);
    } else {
        st->note[0] = '\0';
    }
}
