#include "algorithms/kadane.h"
#include "benchmark/timer.h"
#include "core/memory_tracker.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

SpStatus sp_kadane_diffs(const double *diffs,
                         size_t len,
                         SubarrayResult *out_result,
                         AlgoTracer *tracer) {
    if (!out_result) {
        return SP_ERR_INVALID_ARG;
    }
    memset(out_result, 0, sizeof(*out_result));
    snprintf(out_result->algorithm_name, sizeof(out_result->algorithm_name),
             "Kadane Algoritmasi (O(n))");

    if (!diffs || len == 0) {
        return SP_ERR_EMPTY;
    }

    if (tracer) {
        sp_tracer_reset(tracer);
    }

    sp_mem_reset_run();
    SpTimer timer;
    sp_timer_start(&timer);

    double current_sum = diffs[0];
    double best_sum = diffs[0];
    size_t current_start = 0;
    size_t best_start = 0;
    size_t best_end = 0;
    uint64_t ops = 1;
    uint64_t updates = 1;

    if (tracer) {
        sp_tracer_push(tracer, STEP_KADANE_SCAN,
                       0, 0, 0,
                       diffs[0], current_sum, best_sum, true,
                       "Gun 0->1 (fark %+.2f): cur=%.2f, max=%.2f [0..0]",
                       diffs[0], current_sum, best_sum);
    }

    for (size_t i = 1; i < len; ++i) {
        ops++;
        double extend = current_sum + diffs[i];
        bool restarted = false;
        if (diffs[i] > extend) {
            current_sum = diffs[i];
            current_start = i;
            restarted = true;
            updates++;
        } else {
            current_sum = extend;
        }

        ops++;
        if (current_sum > best_sum) {
            best_sum = current_sum;
            best_start = current_start;
            best_end = i;
            updates++;
        }

        if (tracer) {
            sp_tracer_push(tracer, STEP_KADANE_SCAN,
                           (int64_t)i, (int64_t)best_start, (int64_t)best_end,
                           diffs[i], current_sum, best_sum, restarted,
                           "Gun %zu->%zu (fark %+.2f): %s cur=%.2f | max=%.2f [%zu..%zu]",
                           i, i + 1, diffs[i],
                           restarted ? "YENI BASLAT" : "DEVAM ET",
                           current_sum, best_sum, best_start, best_end);
        }
    }

    sp_timer_stop(&timer);
    SpMemStats ms = sp_mem_get_stats();

    out_result->diff_start = best_start;
    out_result->diff_end = best_end;
    out_result->buy_day = best_start;
    out_result->sell_day = best_end + 1;
    out_result->max_diff_sum = best_sum;
    out_result->gross_profit = best_sum;
    out_result->net_profit = best_sum;
    out_result->is_profitable = (best_sum > 0.0);
    out_result->valid = true;
    out_result->metrics.elapsed_us = sp_timer_elapsed_us(&timer);
    out_result->metrics.aux_peak_bytes = ms.peak_bytes; /* O(1) => 0 heap bytes */
    out_result->metrics.input_bytes = len * sizeof(double);
    out_result->metrics.operations = ops;
    out_result->metrics.swaps_or_writes = updates;

    snprintf(out_result->summary_explanation, sizeof(out_result->summary_explanation),
             "Kadane algoritmasi, %zu gunluk fark dizisini tek geciste (O(n)) ve O(1) ek bellekle taradi. "
             "Her adimda mevcut alt diziyi surdurme veya yeni alt dizi baslatma kararini karsilastirarak "
             "Gun %zu -> Gun %zu araliginda %.2f TL maksimum fark toplamini buldu.",
             len, out_result->buy_day, out_result->sell_day, out_result->max_diff_sum);

    return SP_OK;
}

SpStatus sp_kadane_price_series(const PriceSeries *series,
                                const CommissionConfig *commission,
                                SubarrayResult *out_result,
                                AlgoTracer *tracer) {
    if (!series || !out_result) {
        return SP_ERR_INVALID_ARG;
    }
    if (series->count < 2) {
        return SP_ERR_EMPTY;
    }

    double *diffs = NULL;
    size_t diff_len = 0;
    if (!sp_price_series_compute_diffs(series, &diffs, &diff_len)) {
        return SP_ERR_NO_MEMORY;
    }

    SpStatus st = sp_kadane_diffs(diffs, diff_len, out_result, tracer);
    free(diffs);
    if (st != SP_OK) {
        return st;
    }

    out_result->buy_price = series->points[out_result->buy_day].price;
    out_result->sell_price = series->points[out_result->sell_day].price;
    out_result->gross_profit = out_result->sell_price - out_result->buy_price;

    double fee = 0.0;
    if (commission) {
        fee = commission->fixed_fee +
              (out_result->buy_price + out_result->sell_price) * commission->percent_rate;
    }
    out_result->net_profit = out_result->gross_profit - fee;
    out_result->is_profitable = (out_result->net_profit > 0.0);

    snprintf(out_result->summary_explanation, sizeof(out_result->summary_explanation),
             "Kadane algoritmasi %s serisinde (%zu gun) tek geciste en iyi pencereyi buldu: "
             "Alis=%s (%.2f TL), Satis=%s (%.2f TL), Brut=%.2f TL, Net=%.2f TL.",
             series->symbol, series->count,
             series->points[out_result->buy_day].date, out_result->buy_price,
             series->points[out_result->sell_day].date, out_result->sell_price,
             out_result->gross_profit, out_result->net_profit);

    return SP_OK;
}
