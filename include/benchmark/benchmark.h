#ifndef SMARTPORTFOLIO_BENCHMARK_BENCHMARK_H
#define SMARTPORTFOLIO_BENCHMARK_BENCHMARK_H

#include "core/status.h"
#include "models/sort_result.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
    BENCH_CAT_PORTFOLIO = 0,
    BENCH_CAT_SUBARRAY,
    BENCH_CAT_SORTING
} BenchmarkCategory;

typedef struct {
    BenchmarkCategory category;
    char              algorithm_name[64];
    char              time_complexity[32];
    char              space_complexity[32];
    size_t            dataset_size;
    int               repeats;
    double            min_ms;
    double            avg_ms;
    double            max_ms;
    size_t            aux_memory_bytes;
    size_t            input_memory_bytes;
    uint64_t          operations;
    double            solution_value;      /* Total return or max profit */
    double            optimality_gap_pct;  /* For 0/1 Greedy vs DP; 0 otherwise */
    bool              verified;
} BenchmarkRow;

typedef struct {
    BenchmarkRow *rows;
    size_t        count;
    size_t        capacity;
    uint64_t      seed;
    int           warmup_runs;
    int           measure_runs;
    double        portfolio_budget;
    double        portfolio_risk_limit;
    char          compiler_info[128];
} BenchmarkReport;

typedef struct {
    const size_t *sizes;
    size_t        size_count;
    uint64_t      seed;
    int           warmup_runs;     /* >= 1 */
    int           measure_runs;    /* >= 5 */
    double        portfolio_budget;
    double        portfolio_risk_limit;
    AssetSortKey  sort_key;
    bool          run_portfolio;
    bool          run_subarray;
    bool          run_sorting;
} BenchmarkConfig;

typedef void (*BenchmarkProgressCb)(double fraction, const char *status_msg, void *user_data);

void sp_benchmark_report_init(BenchmarkReport *report);
void sp_benchmark_report_free(BenchmarkReport *report);

SpStatus sp_benchmark_run(const BenchmarkConfig *cfg,
                          BenchmarkReport *out_report,
                          BenchmarkProgressCb progress_cb,
                          void *user_data);

#endif /* SMARTPORTFOLIO_BENCHMARK_BENCHMARK_H */
