#ifndef SMARTPORTFOLIO_CORE_ALGO_TRACE_H
#define SMARTPORTFOLIO_CORE_ALGO_TRACE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
    STEP_DP_ROW_SUMMARY = 0,
    STEP_DP_CELL_UPDATE,
    STEP_DP_BACKTRACK,
    STEP_GREEDY_SORT_ORDER,
    STEP_GREEDY_PICK,
    STEP_GREEDY_SKIP,
    STEP_KADANE_SCAN,
    STEP_DC_SPLIT,
    STEP_DC_CROSS,
    STEP_DC_COMBINE,
    STEP_SORT_COMPARE,
    STEP_SORT_SWAP,
    STEP_SORT_PIVOT,
    STEP_SORT_PARTITION,
    STEP_SORT_SPLIT,
    STEP_SORT_MERGE
} AlgoStepType;

typedef struct {
    AlgoStepType type;
    int64_t      a;
    int64_t      b;
    int64_t      c;
    double       v1;
    double       v2;
    double       v3;
    bool         flag;
    char         note[128];
} AlgoStep;

typedef struct {
    AlgoStep *steps;
    size_t    count;
    size_t    capacity;
    size_t    max_limit;
    bool      truncated;
} AlgoTracer;

bool sp_tracer_init(AlgoTracer *tracer, size_t max_limit);
void sp_tracer_reset(AlgoTracer *tracer);
void sp_tracer_free(AlgoTracer *tracer);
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
                    ...);

#endif /* SMARTPORTFOLIO_CORE_ALGO_TRACE_H */
