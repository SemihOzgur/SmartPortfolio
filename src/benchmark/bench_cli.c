#include "benchmark/benchmark.h"
#include "data/exporter.h"
#include <stdio.h>
#include <string.h>

static void cli_progress(double frac, const char *msg, void *ud) {
    (void)ud;
    printf("\r[%5.1f%%] %-60s", frac * 100.0, msg ? msg : "");
    fflush(stdout);
}

int main(int argc, char **argv) {
    const size_t sizes[] = { 100, 500, 1000, 5000, 10000, 25000, 50000 };
    BenchmarkConfig cfg = {
        .sizes = sizes,
        .size_count = sizeof(sizes) / sizeof(sizes[0]),
        .seed = 2026ULL,
        .warmup_runs = 1,
        .measure_runs = 5,
        .portfolio_budget = 100000.0,
        .portfolio_risk_limit = 75.0,
        .sort_key = SORT_KEY_VOLUME,
        .run_portfolio = true,
        .run_subarray = true,
        .run_sorting = true
    };

    BenchmarkReport report;
    sp_benchmark_report_init(&report);

    printf("SmartPortfolio CLI Benchmark Suite (Seed=%llu, Repeats=%d)\n",
           (unsigned long long)cfg.seed, cfg.measure_runs);

    SpStatus st = sp_benchmark_run(&cfg, &report, cli_progress, NULL);
    printf("\n");
    if (st != SP_OK) {
        fprintf(stderr, "Benchmark failed: %s\n", sp_status_string(st));
        return 1;
    }

    printf("\n%-30s | %-10s | %7s | %9s | %9s | %9s | %10s | %7s\n",
           "Algorithm", "Complexity", "n", "Min(ms)", "Avg(ms)", "Max(ms)", "Aux(KB)", "Gap/OK");
    printf("----------------------------------------------------------------------------------------------------------------\n");
    for (size_t i = 0; i < report.count; ++i) {
        const BenchmarkRow *r = &report.rows[i];
        char tail[32];
        if (r->optimality_gap_pct > 0.0001) {
            snprintf(tail, sizeof(tail), "%%%.2f", r->optimality_gap_pct);
        } else {
            snprintf(tail, sizeof(tail), "%s", r->verified ? "OK" : "FAIL");
        }
        printf("%-30s | %-10s | %7zu | %9.3f | %9.3f | %9.3f | %10.1f | %7s\n",
               r->algorithm_name, r->time_complexity, r->dataset_size,
               r->min_ms, r->avg_ms, r->max_ms,
               (double)r->aux_memory_bytes / 1024.0, tail);
    }

    if (argc >= 2 && strcmp(argv[1], "--export") == 0) {
        sp_export_benchmark_csv(&report, "benchmark_results.csv");
        printf("\nExported: benchmark_results.csv\n");
#ifdef SP_HAVE_CAIRO
        if (sp_export_benchmark_pdf(&report, "benchmark_report.pdf") == SP_OK) {
            printf("Exported: benchmark_report.pdf\n");
        }
#endif
    }

    sp_benchmark_report_free(&report);
    return 0;
}
