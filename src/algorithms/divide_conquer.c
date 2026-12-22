#include "algorithms/divide_conquer.h"
#include "benchmark/timer.h"
#include "core/memory_tracker.h"
#include <float.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    size_t low;
    size_t high;
    double sum;
} DcSubarray;

typedef struct {
    uint64_t    ops;
    uint64_t    combines;
    uint32_t    max_depth;
    AlgoTracer *tracer;
} DcContext;

static DcSubarray find_max_crossing(const double *diffs,
                                    size_t low,
                                    size_t mid,
                                    size_t high,
                                    DcContext *ctx) {
    double left_sum = -DBL_MAX;
    double sum = 0.0;
    size_t max_left = mid;

    for (size_t i = mid + 1; i-- > low;) {
        ctx->ops++;
        sum += diffs[i];
        if (sum > left_sum) {
            left_sum = sum;
            max_left = i;
        }
    }

    double right_sum = -DBL_MAX;
    sum = 0.0;
    size_t max_right = mid + 1;

    for (size_t j = mid + 1; j <= high; ++j) {
        ctx->ops++;
        sum += diffs[j];
        if (sum > right_sum) {
            right_sum = sum;
            max_right = j;
        }
    }

    DcSubarray cross = { max_left, max_right, left_sum + right_sum };
    if (ctx->tracer) {
        sp_tracer_push(ctx->tracer, STEP_DC_CROSS,
                       (int64_t)max_left, (int64_t)mid, (int64_t)max_right,
                       left_sum, right_sum, cross.sum, true,
                       "Ortadan gecen [%zu..%zu] (mid=%zu): sol=%.2f + sag=%.2f = %.2f",
                       max_left, max_right, mid, left_sum, right_sum, cross.sum);
    }
    return cross;
}

static DcSubarray dc_solve_rec(const double *diffs,
                               size_t low,
                               size_t high,
                               uint32_t depth,
                               DcContext *ctx) {
    if (depth > ctx->max_depth) {
        ctx->max_depth = depth;
    }

    if (low == high) {
        ctx->ops++;
        DcSubarray base = { low, high, diffs[low] };
        return base;
    }

    size_t mid = low + (high - low) / 2;
    if (ctx->tracer) {
        sp_tracer_push(ctx->tracer, STEP_DC_SPLIT,
                       (int64_t)low, (int64_t)mid, (int64_t)high,
                       (double)depth, 0.0, 0.0, true,
                       "Bol (derinlik %u): [%zu..%zu] -> [%zu..%zu] + [%zu..%zu]",
                       depth, low, high, low, mid, mid + 1, high);
    }

    DcSubarray left = dc_solve_rec(diffs, low, mid, depth + 1, ctx);
    DcSubarray right = dc_solve_rec(diffs, mid + 1, high, depth + 1, ctx);
    DcSubarray cross = find_max_crossing(diffs, low, mid, high, ctx);

    ctx->ops += 2;
    ctx->combines++;

    DcSubarray winner;
    const char *winner_label;
    if (left.sum >= right.sum && left.sum >= cross.sum) {
        winner = left;
        winner_label = "SOL";
    } else if (right.sum >= left.sum && right.sum >= cross.sum) {
        winner = right;
        winner_label = "SAG";
    } else {
        winner = cross;
        winner_label = "ORTA";
    }

    if (ctx->tracer) {
        sp_tracer_push(ctx->tracer, STEP_DC_COMBINE,
                       (int64_t)winner.low, (int64_t)mid, (int64_t)winner.high,
                       left.sum, right.sum, cross.sum, true,
                       "Birlestir [%zu..%zu]: sol=%.2f, sag=%.2f, orta=%.2f -> %s (%.2f)",
                       low, high, left.sum, right.sum, cross.sum, winner_label, winner.sum);
    }

    return winner;
}

SpStatus sp_divide_conquer_diffs(const double *diffs,
                                 size_t len,
                                 SubarrayResult *out_result,
                                 AlgoTracer *tracer) {
    if (!out_result) {
        return SP_ERR_INVALID_ARG;
    }
    memset(out_result, 0, sizeof(*out_result));
    snprintf(out_result->algorithm_name, sizeof(out_result->algorithm_name),
             "Divide & Conquer (O(n log n))");

    if (!diffs || len == 0) {
        return SP_ERR_EMPTY;
    }

    if (tracer) {
        sp_tracer_reset(tracer);
    }

    sp_mem_reset_run();
    SpTimer timer;
    sp_timer_start(&timer);

    DcContext ctx = { 0, 0, 0, tracer };
    DcSubarray best = dc_solve_rec(diffs, 0, len - 1, 1, &ctx);

    sp_timer_stop(&timer);
    SpMemStats ms = sp_mem_get_stats();

    out_result->diff_start = best.low;
    out_result->diff_end = best.high;
    out_result->buy_day = best.low;
    out_result->sell_day = best.high + 1;
    out_result->max_diff_sum = best.sum;
    out_result->gross_profit = best.sum;
    out_result->net_profit = best.sum;
    out_result->is_profitable = (best.sum > 0.0);
    out_result->valid = true;
    out_result->metrics.elapsed_us = sp_timer_elapsed_us(&timer);
    out_result->metrics.aux_peak_bytes = ms.peak_bytes;
    out_result->metrics.stack_est_bytes = (size_t)ctx.max_depth * 96u;
    out_result->metrics.input_bytes = len * sizeof(double);
    out_result->metrics.operations = ctx.ops;
    out_result->metrics.swaps_or_writes = ctx.combines;
    out_result->metrics.max_recursion_depth = ctx.max_depth;

    snprintf(out_result->summary_explanation, sizeof(out_result->summary_explanation),
             "Divide & Conquer algoritmasi diziyi ozyinelemeli olarak (derinlik=%u) ikiye bolerek "
             "sol, sag ve ortadan gecen alt dizileri karsilastirdi. Gun %zu -> Gun %zu araliginda "
             "%.2f TL maksimum kazanci O(n log n) zamanda dogruladi.",
             ctx.max_depth, out_result->buy_day, out_result->sell_day, out_result->max_diff_sum);

    return SP_OK;
}

SpStatus sp_divide_conquer_price_series(const PriceSeries *series,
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

    SpStatus st = sp_divide_conquer_diffs(diffs, diff_len, out_result, tracer);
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
             "Divide & Conquer algoritmasi %s serisinde (%zu gun, ozyineleme derinligi=%u) "
             "Alis=%s (%.2f TL), Satis=%s (%.2f TL), Brut=%.2f TL, Net=%.2f TL sonucunu uretti.",
             series->symbol, series->count, out_result->metrics.max_recursion_depth,
             series->points[out_result->buy_day].date, out_result->buy_price,
             series->points[out_result->sell_day].date, out_result->sell_price,
             out_result->gross_profit, out_result->net_profit);

    return SP_OK;
}
