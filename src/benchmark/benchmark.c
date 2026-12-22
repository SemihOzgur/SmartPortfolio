#include "benchmark/benchmark.h"
#include "algorithms/divide_conquer.h"
#include "algorithms/fractional_knapsack.h"
#include "algorithms/greedy_01.h"
#include "algorithms/kadane.h"
#include "algorithms/knapsack_dp.h"
#include "algorithms/merge_sort.h"
#include "algorithms/quick_sort.h"
#include "data/generator.h"
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void sp_benchmark_report_init(BenchmarkReport *report) {
    if (!report) {
        return;
    }
    memset(report, 0, sizeof(*report));
#if defined(__clang__)
    snprintf(report->compiler_info, sizeof(report->compiler_info),
             "Clang %d.%d.%d | C17", __clang_major__, __clang_minor__, __clang_patchlevel__);
#elif defined(__GNUC__)
    snprintf(report->compiler_info, sizeof(report->compiler_info),
             "GCC %d.%d.%d | C17", __GNUC__, __GNUC_MINOR__, __GNUC_PATCHLEVEL__);
#else
    snprintf(report->compiler_info, sizeof(report->compiler_info), "C17 Compiler");
#endif
}

void sp_benchmark_report_free(BenchmarkReport *report) {
    if (!report) {
        return;
    }
    free(report->rows);
    memset(report, 0, sizeof(*report));
}

static bool report_push_row(BenchmarkReport *report, const BenchmarkRow *row) {
    if (report->count >= report->capacity) {
        size_t next_cap = (report->capacity == 0) ? 32 : report->capacity * 2;
        BenchmarkRow *grown = (BenchmarkRow *)realloc(report->rows, next_cap * sizeof(BenchmarkRow));
        if (!grown) {
            return false;
        }
        report->rows = grown;
        report->capacity = next_cap;
    }
    report->rows[report->count++] = *row;
    return true;
}

static void emit_progress(BenchmarkProgressCb cb, void *ud, size_t done, size_t total, const char *msg) {
    if (cb && total > 0) {
        double frac = (double)done / (double)total;
        if (frac > 1.0) frac = 1.0;
        cb(frac, msg, ud);
    }
}

SpStatus sp_benchmark_run(const BenchmarkConfig *cfg,
                          BenchmarkReport *out_report,
                          BenchmarkProgressCb progress_cb,
                          void *user_data) {
    if (!cfg || !out_report || !cfg->sizes || cfg->size_count == 0) {
        return SP_ERR_INVALID_ARG;
    }

    sp_benchmark_report_free(out_report);
    sp_benchmark_report_init(out_report);

    int warmup = (cfg->warmup_runs >= 1) ? cfg->warmup_runs : 1;
    int repeats = (cfg->measure_runs >= 5) ? cfg->measure_runs : 5;

    out_report->seed = cfg->seed;
    out_report->warmup_runs = warmup;
    out_report->measure_runs = repeats;
    out_report->portfolio_budget = cfg->portfolio_budget;
    out_report->portfolio_risk_limit = cfg->portfolio_risk_limit;

    size_t algos_per_size = (cfg->run_portfolio ? 4u : 0u) +
                            (cfg->run_subarray ? 2u : 0u) +
                            (cfg->run_sorting ? 2u : 0u);
    if (algos_per_size == 0) {
        return SP_ERR_INVALID_ARG;
    }
    size_t total_steps = cfg->size_count * algos_per_size;
    size_t done_steps = 0;

    for (size_t s = 0; s < cfg->size_count; ++s) {
        size_t n = cfg->sizes[s];
        if (n < 2) {
            continue;
        }

        AssetList base_assets;
        sp_asset_list_init(&base_assets);
        if (cfg->run_portfolio || cfg->run_sorting) {
            AssetGenConfig agen = sp_default_asset_gen_config(n, cfg->seed + (uint64_t)n);
            SpStatus st = sp_generate_assets(&agen, &base_assets);
            if (st != SP_OK) {
                sp_asset_list_free(&base_assets);
                return st;
            }
        }

        /* ================= MODULE A: PORTFOLIO ================= */
        if (cfg->run_portfolio) {
            /* Keep DP scale step proportional so 50,000-asset benchmarks stay responsive and honest */
            double dp_step = (cfg->portfolio_budget > 50000.0) ? 100.0 : 10.0;
            if (n >= 10000) {
                dp_step = ceil(cfg->portfolio_budget / 250.0);
                if (dp_step < 100.0) dp_step = 100.0;
            } else if (n >= 5000) {
                dp_step = ceil(cfg->portfolio_budget / 500.0);
                if (dp_step < 50.0) dp_step = 50.0;
            }

            double dp_ref_return = 0.0;

            /* A1: 0/1 Knapsack DP */
            {
                char msg[128];
                snprintf(msg, sizeof(msg), "n=%zu: 0/1 Knapsack DP olculuyor...", n);
                emit_progress(progress_cb, user_data, done_steps, total_steps, msg);

                KnapsackDpConfig dpc = {
                    .budget = cfg->portfolio_budget,
                    .risk_limit = cfg->portfolio_risk_limit,
                    .scale_step = dp_step,
                    .max_dp_units = 50000u
                };
                double min_ms = DBL_MAX, max_ms = 0.0, sum_ms = 0.0;
                size_t aux_mem = 0, inp_mem = 0;
                uint64_t ops = 0;
                bool ok = true;

                for (int r = 0; r < warmup + repeats; ++r) {
                    PortfolioResult res;
                    sp_portfolio_result_init(&res);
                    SpStatus st = sp_knapsack_dp_solve(&base_assets, &dpc, &res, NULL);
                    if (st != SP_OK || res.used_capital > cfg->portfolio_budget + 1e-6) {
                        ok = false;
                    }
                    if (r >= warmup) {
                        double ms = res.metrics.elapsed_us / 1000.0;
                        if (ms < min_ms) min_ms = ms;
                        if (ms > max_ms) max_ms = ms;
                        sum_ms += ms;
                        aux_mem = res.metrics.aux_peak_bytes;
                        inp_mem = res.metrics.input_bytes;
                        ops = res.metrics.operations;
                        dp_ref_return = res.total_expected_return;
                    }
                    sp_portfolio_result_free(&res);
                }

                BenchmarkRow row;
                memset(&row, 0, sizeof(row));
                row.category = BENCH_CAT_PORTFOLIO;
                snprintf(row.algorithm_name, sizeof(row.algorithm_name), "0/1 Knapsack (DP)");
                snprintf(row.time_complexity, sizeof(row.time_complexity), "O(nW)");
                snprintf(row.space_complexity, sizeof(row.space_complexity), "O(W + nW/8)");
                row.dataset_size = n;
                row.repeats = repeats;
                row.min_ms = min_ms;
                row.avg_ms = sum_ms / (double)repeats;
                row.max_ms = max_ms;
                row.aux_memory_bytes = aux_mem;
                row.input_memory_bytes = inp_mem;
                row.operations = ops;
                row.solution_value = dp_ref_return;
                row.optimality_gap_pct = 0.0;
                row.verified = ok;
                report_push_row(out_report, &row);
                done_steps++;
            }

            /* A3: 0/1 Greedy Heuristic */
            {
                char msg[128];
                snprintf(msg, sizeof(msg), "n=%zu: 0/1 Greedy Sezgiseli olculuyor...", n);
                emit_progress(progress_cb, user_data, done_steps, total_steps, msg);

                Greedy01Config gcfg = {
                    .budget = cfg->portfolio_budget,
                    .risk_limit = cfg->portfolio_risk_limit
                };
                double min_ms = DBL_MAX, max_ms = 0.0, sum_ms = 0.0;
                size_t aux_mem = 0, inp_mem = 0;
                uint64_t ops = 0;
                double greedy_ret = 0.0;
                bool ok = true;

                for (int r = 0; r < warmup + repeats; ++r) {
                    PortfolioResult res;
                    sp_portfolio_result_init(&res);
                    SpStatus st = sp_greedy_01_solve(&base_assets, &gcfg, &res, NULL);
                    if (st != SP_OK || res.used_capital > cfg->portfolio_budget + 1e-6) {
                        ok = false;
                    }
                    if (r >= warmup) {
                        double ms = res.metrics.elapsed_us / 1000.0;
                        if (ms < min_ms) min_ms = ms;
                        if (ms > max_ms) max_ms = ms;
                        sum_ms += ms;
                        aux_mem = res.metrics.aux_peak_bytes;
                        inp_mem = res.metrics.input_bytes;
                        ops = res.metrics.operations;
                        greedy_ret = res.total_expected_return;
                    }
                    sp_portfolio_result_free(&res);
                }

                BenchmarkRow row;
                memset(&row, 0, sizeof(row));
                row.category = BENCH_CAT_PORTFOLIO;
                snprintf(row.algorithm_name, sizeof(row.algorithm_name), "0/1 Greedy Sezgiseli");
                snprintf(row.time_complexity, sizeof(row.time_complexity), "O(n log n)");
                snprintf(row.space_complexity, sizeof(row.space_complexity), "O(n)");
                row.dataset_size = n;
                row.repeats = repeats;
                row.min_ms = min_ms;
                row.avg_ms = sum_ms / (double)repeats;
                row.max_ms = max_ms;
                row.aux_memory_bytes = aux_mem;
                row.input_memory_bytes = inp_mem;
                row.operations = ops;
                row.solution_value = greedy_ret;
                row.optimality_gap_pct = sp_compute_optimality_gap(dp_ref_return, greedy_ret);
                row.verified = ok;
                report_push_row(out_report, &row);
                done_steps++;
            }

            /* A2a: Fractional Knapsack (Return/Cost) */
            {
                char msg[128];
                snprintf(msg, sizeof(msg), "n=%zu: Fractional Knapsack (Getiri/Maliyet)...", n);
                emit_progress(progress_cb, user_data, done_steps, total_steps, msg);

                FractionalKnapsackConfig fcfg = {
                    .budget = cfg->portfolio_budget,
                    .risk_limit = cfg->portfolio_risk_limit,
                    .ratio_mode = FRACTIONAL_RATIO_RETURN_COST,
                    .respect_max_quantity = false
                };
                double min_ms = DBL_MAX, max_ms = 0.0, sum_ms = 0.0;
                size_t aux_mem = 0, inp_mem = 0;
                uint64_t ops = 0;
                double frac_ret = 0.0;
                bool ok = true;

                for (int r = 0; r < warmup + repeats; ++r) {
                    PortfolioResult res;
                    sp_portfolio_result_init(&res);
                    SpStatus st = sp_fractional_knapsack_solve(&base_assets, &fcfg, &res, NULL);
                    if (st != SP_OK || res.used_capital > cfg->portfolio_budget + 1e-6) {
                        ok = false;
                    }
                    if (r >= warmup) {
                        double ms = res.metrics.elapsed_us / 1000.0;
                        if (ms < min_ms) min_ms = ms;
                        if (ms > max_ms) max_ms = ms;
                        sum_ms += ms;
                        aux_mem = res.metrics.aux_peak_bytes;
                        inp_mem = res.metrics.input_bytes;
                        ops = res.metrics.operations;
                        frac_ret = res.total_expected_return;
                    }
                    sp_portfolio_result_free(&res);
                }

                BenchmarkRow row;
                memset(&row, 0, sizeof(row));
                row.category = BENCH_CAT_PORTFOLIO;
                snprintf(row.algorithm_name, sizeof(row.algorithm_name), "Fractional (Getiri/Maliyet)");
                snprintf(row.time_complexity, sizeof(row.time_complexity), "O(n log n)");
                snprintf(row.space_complexity, sizeof(row.space_complexity), "O(n)");
                row.dataset_size = n;
                row.repeats = repeats;
                row.min_ms = min_ms;
                row.avg_ms = sum_ms / (double)repeats;
                row.max_ms = max_ms;
                row.aux_memory_bytes = aux_mem;
                row.input_memory_bytes = inp_mem;
                row.operations = ops;
                row.solution_value = frac_ret;
                row.optimality_gap_pct = 0.0;
                row.verified = ok && (frac_ret + 1e-6 >= dp_ref_return);
                report_push_row(out_report, &row);
                done_steps++;
            }

            /* A2b: Fractional Risk-Aware Greedy (Return/Risk) */
            {
                char msg[128];
                snprintf(msg, sizeof(msg), "n=%zu: Risk-Duyarli Greedy (Getiri/Risk)...", n);
                emit_progress(progress_cb, user_data, done_steps, total_steps, msg);

                FractionalKnapsackConfig rcfg = {
                    .budget = cfg->portfolio_budget,
                    .risk_limit = cfg->portfolio_risk_limit,
                    .ratio_mode = FRACTIONAL_RATIO_RETURN_RISK,
                    .respect_max_quantity = false
                };
                double min_ms = DBL_MAX, max_ms = 0.0, sum_ms = 0.0;
                size_t aux_mem = 0, inp_mem = 0;
                uint64_t ops = 0;
                double risk_ret = 0.0;
                bool ok = true;

                for (int r = 0; r < warmup + repeats; ++r) {
                    PortfolioResult res;
                    sp_portfolio_result_init(&res);
                    SpStatus st = sp_fractional_knapsack_solve(&base_assets, &rcfg, &res, NULL);
                    if (st != SP_OK || res.used_capital > cfg->portfolio_budget + 1e-6) {
                        ok = false;
                    }
                    if (r >= warmup) {
                        double ms = res.metrics.elapsed_us / 1000.0;
                        if (ms < min_ms) min_ms = ms;
                        if (ms > max_ms) max_ms = ms;
                        sum_ms += ms;
                        aux_mem = res.metrics.aux_peak_bytes;
                        inp_mem = res.metrics.input_bytes;
                        ops = res.metrics.operations;
                        risk_ret = res.total_expected_return;
                    }
                    sp_portfolio_result_free(&res);
                }

                BenchmarkRow row;
                memset(&row, 0, sizeof(row));
                row.category = BENCH_CAT_PORTFOLIO;
                snprintf(row.algorithm_name, sizeof(row.algorithm_name), "Fractional (Getiri/Risk)");
                snprintf(row.time_complexity, sizeof(row.time_complexity), "O(n log n)");
                snprintf(row.space_complexity, sizeof(row.space_complexity), "O(n)");
                row.dataset_size = n;
                row.repeats = repeats;
                row.min_ms = min_ms;
                row.avg_ms = sum_ms / (double)repeats;
                row.max_ms = max_ms;
                row.aux_memory_bytes = aux_mem;
                row.input_memory_bytes = inp_mem;
                row.operations = ops;
                row.solution_value = risk_ret;
                row.optimality_gap_pct = 0.0;
                row.verified = ok;
                report_push_row(out_report, &row);
                done_steps++;
            }
        }

        /* ================= MODULE B: MAX SUBARRAY ================= */
        if (cfg->run_subarray) {
            PriceSeries series;
            sp_price_series_init(&series, "BENCH");
            PriceGenConfig pgen = sp_default_price_gen_config(n + 1, cfg->seed + (uint64_t)n);
            SpStatus st = sp_generate_price_series(&pgen, &series);
            if (st != SP_OK) {
                sp_asset_list_free(&base_assets);
                sp_price_series_free(&series);
                return st;
            }
            double *diffs = NULL;
            size_t diff_len = 0;
            sp_price_series_compute_diffs(&series, &diffs, &diff_len);

            double kadane_sum = 0.0;

            /* B1: Kadane */
            {
                char msg[128];
                snprintf(msg, sizeof(msg), "n=%zu: Kadane O(n) olculuyor...", n);
                emit_progress(progress_cb, user_data, done_steps, total_steps, msg);

                double min_ms = DBL_MAX, max_ms = 0.0, sum_ms = 0.0;
                size_t aux_mem = 0, inp_mem = 0;
                uint64_t ops = 0;
                bool ok = true;

                for (int r = 0; r < warmup + repeats; ++r) {
                    SubarrayResult res;
                    SpStatus kst = sp_kadane_diffs(diffs, diff_len, &res, NULL);
                    if (kst != SP_OK || !res.valid) ok = false;
                    if (r >= warmup) {
                        double ms = res.metrics.elapsed_us / 1000.0;
                        if (ms < min_ms) min_ms = ms;
                        if (ms > max_ms) max_ms = ms;
                        sum_ms += ms;
                        aux_mem = res.metrics.aux_peak_bytes;
                        inp_mem = res.metrics.input_bytes;
                        ops = res.metrics.operations;
                        kadane_sum = res.max_diff_sum;
                    }
                }

                BenchmarkRow row;
                memset(&row, 0, sizeof(row));
                row.category = BENCH_CAT_SUBARRAY;
                snprintf(row.algorithm_name, sizeof(row.algorithm_name), "Kadane Algoritmasi");
                snprintf(row.time_complexity, sizeof(row.time_complexity), "O(n)");
                snprintf(row.space_complexity, sizeof(row.space_complexity), "O(1)");
                row.dataset_size = n;
                row.repeats = repeats;
                row.min_ms = min_ms;
                row.avg_ms = sum_ms / (double)repeats;
                row.max_ms = max_ms;
                row.aux_memory_bytes = aux_mem;
                row.input_memory_bytes = inp_mem;
                row.operations = ops;
                row.solution_value = kadane_sum;
                row.verified = ok;
                report_push_row(out_report, &row);
                done_steps++;
            }

            /* B2: Divide & Conquer */
            {
                char msg[128];
                snprintf(msg, sizeof(msg), "n=%zu: Divide & Conquer O(n log n) olculuyor...", n);
                emit_progress(progress_cb, user_data, done_steps, total_steps, msg);

                double min_ms = DBL_MAX, max_ms = 0.0, sum_ms = 0.0;
                size_t aux_mem = 0, inp_mem = 0;
                uint64_t ops = 0;
                double dc_sum = 0.0;
                bool ok = true;

                for (int r = 0; r < warmup + repeats; ++r) {
                    SubarrayResult res;
                    SpStatus dst = sp_divide_conquer_diffs(diffs, diff_len, &res, NULL);
                    if (dst != SP_OK || !res.valid) ok = false;
                    if (r >= warmup) {
                        double ms = res.metrics.elapsed_us / 1000.0;
                        if (ms < min_ms) min_ms = ms;
                        if (ms > max_ms) max_ms = ms;
                        sum_ms += ms;
                        aux_mem = res.metrics.aux_peak_bytes + res.metrics.stack_est_bytes;
                        inp_mem = res.metrics.input_bytes;
                        ops = res.metrics.operations;
                        dc_sum = res.max_diff_sum;
                    }
                }

                BenchmarkRow row;
                memset(&row, 0, sizeof(row));
                row.category = BENCH_CAT_SUBARRAY;
                snprintf(row.algorithm_name, sizeof(row.algorithm_name), "Divide & Conquer");
                snprintf(row.time_complexity, sizeof(row.time_complexity), "O(n log n)");
                snprintf(row.space_complexity, sizeof(row.space_complexity), "O(log n)");
                row.dataset_size = n;
                row.repeats = repeats;
                row.min_ms = min_ms;
                row.avg_ms = sum_ms / (double)repeats;
                row.max_ms = max_ms;
                row.aux_memory_bytes = aux_mem;
                row.input_memory_bytes = inp_mem;
                row.operations = ops;
                row.solution_value = dc_sum;
                double tol = 1e-6 + 1e-9 * fmax(fabs(dc_sum), fabs(kadane_sum));
                row.verified = ok && (fabs(dc_sum - kadane_sum) <= tol);
                report_push_row(out_report, &row);
                done_steps++;
            }

            free(diffs);
            sp_price_series_free(&series);
        }

        /* ================= MODULE C: SORTING ================= */
        if (cfg->run_sorting) {
            Asset *work = (Asset *)malloc(n * sizeof(Asset));
            if (!work) {
                sp_asset_list_free(&base_assets);
                return SP_ERR_NO_MEMORY;
            }

            /* C1: Merge Sort */
            {
                char msg[128];
                snprintf(msg, sizeof(msg), "n=%zu: Merge Sort olculuyor...", n);
                emit_progress(progress_cb, user_data, done_steps, total_steps, msg);

                double min_ms = DBL_MAX, max_ms = 0.0, sum_ms = 0.0;
                size_t aux_mem = 0, inp_mem = 0;
                uint64_t ops = 0;
                bool ok = true;

                for (int r = 0; r < warmup + repeats; ++r) {
                    memcpy(work, base_assets.items, n * sizeof(Asset));
                    SortResult res;
                    SpStatus mst = sp_merge_sort_assets(work, n, cfg->sort_key, SORT_DESC, &res, NULL);
                    if (mst != SP_OK || !res.verified_sorted) ok = false;
                    if (r >= warmup) {
                        double ms = res.metrics.elapsed_us / 1000.0;
                        if (ms < min_ms) min_ms = ms;
                        if (ms > max_ms) max_ms = ms;
                        sum_ms += ms;
                        aux_mem = res.metrics.aux_peak_bytes;
                        inp_mem = res.metrics.input_bytes;
                        ops = res.metrics.operations;
                    }
                }

                BenchmarkRow row;
                memset(&row, 0, sizeof(row));
                row.category = BENCH_CAT_SORTING;
                snprintf(row.algorithm_name, sizeof(row.algorithm_name), "Merge Sort");
                snprintf(row.time_complexity, sizeof(row.time_complexity), "O(n log n)");
                snprintf(row.space_complexity, sizeof(row.space_complexity), "O(n)");
                row.dataset_size = n;
                row.repeats = repeats;
                row.min_ms = min_ms;
                row.avg_ms = sum_ms / (double)repeats;
                row.max_ms = max_ms;
                row.aux_memory_bytes = aux_mem;
                row.input_memory_bytes = inp_mem;
                row.operations = ops;
                row.verified = ok;
                report_push_row(out_report, &row);
                done_steps++;
            }

            /* C2: Quick Sort */
            {
                char msg[128];
                snprintf(msg, sizeof(msg), "n=%zu: Quick Sort olculuyor...", n);
                emit_progress(progress_cb, user_data, done_steps, total_steps, msg);

                double min_ms = DBL_MAX, max_ms = 0.0, sum_ms = 0.0;
                size_t aux_mem = 0, inp_mem = 0;
                uint64_t ops = 0;
                bool ok = true;

                for (int r = 0; r < warmup + repeats; ++r) {
                    memcpy(work, base_assets.items, n * sizeof(Asset));
                    SortResult res;
                    SpStatus qst = sp_quick_sort_assets(work, n, cfg->sort_key, SORT_DESC,
                                                        QUICKSORT_PIVOT_MEDIAN3, cfg->seed, &res, NULL);
                    if (qst != SP_OK || !res.verified_sorted) ok = false;
                    if (r >= warmup) {
                        double ms = res.metrics.elapsed_us / 1000.0;
                        if (ms < min_ms) min_ms = ms;
                        if (ms > max_ms) max_ms = ms;
                        sum_ms += ms;
                        aux_mem = res.metrics.aux_peak_bytes + res.metrics.stack_est_bytes;
                        inp_mem = res.metrics.input_bytes;
                        ops = res.metrics.operations;
                    }
                }

                BenchmarkRow row;
                memset(&row, 0, sizeof(row));
                row.category = BENCH_CAT_SORTING;
                snprintf(row.algorithm_name, sizeof(row.algorithm_name), "Quick Sort (Median3)");
                snprintf(row.time_complexity, sizeof(row.time_complexity), "O(n log n)");
                snprintf(row.space_complexity, sizeof(row.space_complexity), "O(log n)");
                row.dataset_size = n;
                row.repeats = repeats;
                row.min_ms = min_ms;
                row.avg_ms = sum_ms / (double)repeats;
                row.max_ms = max_ms;
                row.aux_memory_bytes = aux_mem;
                row.input_memory_bytes = inp_mem;
                row.operations = ops;
                row.verified = ok;
                report_push_row(out_report, &row);
                done_steps++;
            }

            free(work);
        }

        sp_asset_list_free(&base_assets);
    }

    emit_progress(progress_cb, user_data, total_steps, total_steps, "Benchmark tamamlandi.");
    return SP_OK;
}
