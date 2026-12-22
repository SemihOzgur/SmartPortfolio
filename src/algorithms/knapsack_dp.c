#include "algorithms/knapsack_dp.h"
#include "benchmark/timer.h"
#include "core/bitset.h"
#include "core/memory_tracker.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint32_t orig_index;
    size_t   weight_units;
    double   price;
    double   value;
    double   risk;
} DpItem;

SpStatus sp_knapsack_dp_solve(const AssetList *assets,
                              const KnapsackDpConfig *config,
                              PortfolioResult *out_result,
                              AlgoTracer *tracer) {
    if (!assets || !config || !out_result || config->budget < 0.0 || config->risk_limit < 0.0) {
        return SP_ERR_INVALID_ARG;
    }

    sp_portfolio_result_free(out_result);
    sp_portfolio_result_init(out_result);
    out_result->total_budget = config->budget;
    out_result->risk_limit = config->risk_limit;
    out_result->remaining_capital = config->budget;
    snprintf(out_result->algorithm_name, sizeof(out_result->algorithm_name),
             "0/1 Knapsack (Dynamic Programming)");

    if (tracer) {
        sp_tracer_reset(tracer);
    }

    size_t max_dp_units = (config->max_dp_units > 0) ? config->max_dp_units : 200000u;
    double delta = config->scale_step;
    if (delta <= 0.0) {
        delta = 1.0;
        if (config->budget > (double)max_dp_units) {
            delta = ceil(config->budget / (double)max_dp_units);
        }
    }

    size_t W = (size_t)floor((config->budget + 1e-9) / delta);
    if (W > max_dp_units) {
        delta = ceil(config->budget / (double)max_dp_units);
        W = (size_t)floor((config->budget + 1e-9) / delta);
    }

    out_result->scale_step = delta;
    out_result->dp_capacity_units = W;
    out_result->metrics.input_bytes = assets->count * sizeof(Asset);

    sp_mem_reset_run();
    SpTimer timer;
    sp_timer_start(&timer);

    /* Filter assets by risk threshold (eligibility filter) and positive value/cost */
    DpItem *items = NULL;
    size_t n = 0;
    if (assets->count > 0) {
        items = (DpItem *)sp_malloc(assets->count * sizeof(DpItem));
        if (!items) {
            return SP_ERR_NO_MEMORY;
        }
        for (size_t i = 0; i < assets->count; ++i) {
            const Asset *a = &assets->items[i];
            if (a->risk_score <= config->risk_limit + 1e-9 && a->price > 0.0 && a->expected_return > 0.0) {
                size_t w_u = (size_t)ceil((a->price - 1e-9) / delta);
                if (w_u == 0) {
                    w_u = 1;
                }
                items[n].orig_index = (uint32_t)i;
                items[n].weight_units = w_u;
                items[n].price = a->price;
                items[n].value = a->expected_return;
                items[n].risk = a->risk_score;
                n++;
            }
        }
    }

    out_result->eligible_count = n;

    if (n == 0 || W == 0) {
        sp_free(items);
        sp_timer_stop(&timer);
        SpMemStats ms = sp_mem_get_stats();
        out_result->metrics.elapsed_us = sp_timer_elapsed_us(&timer);
        out_result->metrics.aux_peak_bytes = ms.peak_bytes;
        snprintf(out_result->summary_explanation, sizeof(out_result->summary_explanation),
                 "Risk limiti (<= %.1f) ve mevcut sermaye (%.2f TL) altinda secilebilecek uygun varlik bulunamadi.",
                 config->risk_limit, config->budget);
        return SP_OK;
    }

    /* 1D Bottom-Up DP table O(W) + 1-bit/cell keep BitMatrix for exact backtracking */
    double *dp = (double *)sp_calloc(W + 1, sizeof(double));
    SpBitMatrix keep;
    if (!dp || !sp_bitmatrix_init(&keep, n, W + 1)) {
        sp_free(dp);
        sp_bitmatrix_free(&keep);
        sp_free(items);
        return SP_ERR_NO_MEMORY;
    }

    uint64_t ops = 0;
    uint64_t writes = 0;

    for (size_t i = 0; i < n; ++i) {
        size_t wi = items[i].weight_units;
        double vi = items[i].value;
        size_t updates_in_row = 0;

        if (wi <= W) {
            for (size_t w = W + 1; w-- > wi;) {
                ops++;
                double take = dp[w - wi] + vi;
                double skip = dp[w];
                if (take > skip + 1e-12) {
                    dp[w] = take;
                    sp_bitmatrix_set(&keep, i, w);
                    writes++;
                    updates_in_row++;
                    if (tracer && (w == W || (W <= 40) || (updates_in_row <= 2 && w % ((W / 8) + 1) == 0))) {
                        sp_tracer_push(tracer, STEP_DP_CELL_UPDATE,
                                       (int64_t)i, (int64_t)w, (int64_t)wi,
                                       take, skip, dp[w], true,
                                       "%s: dp[%zu] = max(%.1f, dp[%zu]+%.1f=%.1f) -> AL",
                                       assets->items[items[i].orig_index].symbol,
                                       w, skip, w - wi, vi, take);
                    }
                }
            }
        }

        if (tracer) {
            sp_tracer_push(tracer, STEP_DP_ROW_SUMMARY,
                           (int64_t)i, (int64_t)wi, (int64_t)updates_in_row,
                           dp[W], vi, items[i].price, (updates_in_row > 0),
                           "Varlik #%zu (%s, %.0f TL, +%.1f TL) islendi -> dp[W]=%.1f TL (%zu guncelleme)",
                           i + 1, assets->items[items[i].orig_index].symbol,
                           items[i].price, vi, dp[W], updates_in_row);
        }
    }

    /* Exact Backtracking from keep BitMatrix */
    uint32_t *picked_pos = (uint32_t *)sp_malloc(n * sizeof(uint32_t));
    if (!picked_pos) {
        sp_free(dp);
        sp_bitmatrix_free(&keep);
        sp_free(items);
        return SP_ERR_NO_MEMORY;
    }

    size_t picked_count = 0;
    size_t rem_w = W;
    for (size_t i = n; i-- > 0;) {
        ops++;
        if (sp_bitmatrix_get(&keep, i, rem_w)) {
            picked_pos[picked_count++] = (uint32_t)i;
            rem_w -= items[i].weight_units;
            if (tracer) {
                const Asset *a = &assets->items[items[i].orig_index];
                sp_tracer_push(tracer, STEP_DP_BACKTRACK,
                               (int64_t)items[i].orig_index, (int64_t)rem_w, (int64_t)items[i].weight_units,
                               a->price, a->expected_return, (double)rem_w * delta, true,
                               "Geri izleme: %s SECILDI (Maliyet: %.0f TL, Getiri: +%.1f TL, Kalan birim: %zu)",
                               a->symbol, a->price, a->expected_return, rem_w);
            }
        }
    }

    sp_timer_stop(&timer);
    SpMemStats ms = sp_mem_get_stats();

    /* Build output result outside core timer (UI/report structure) */
    if (picked_count > 0) {
        out_result->selections = (PortfolioSelection *)calloc(picked_count, sizeof(PortfolioSelection));
        if (!out_result->selections) {
            sp_free(picked_pos);
            sp_free(dp);
            sp_bitmatrix_free(&keep);
            sp_free(items);
            return SP_ERR_NO_MEMORY;
        }

        double used = 0.0;
        double total_ret = 0.0;
        double risk_weighted_sum = 0.0;

        /* Store in ascending asset index order */
        for (size_t k = 0; k < picked_count; ++k) {
            uint32_t idx_in_items = picked_pos[picked_count - 1 - k];
            const Asset *a = &assets->items[items[idx_in_items].orig_index];
            PortfolioSelection *sel = &out_result->selections[k];
            sel->asset_index = items[idx_in_items].orig_index;
            snprintf(sel->symbol, sizeof(sel->symbol), "%s", a->symbol);
            snprintf(sel->name, sizeof(sel->name), "%s", a->name);
            sel->unit_price = a->price;
            sel->unit_return = a->expected_return;
            sel->risk_score = a->risk_score;
            sel->ratio_used = a->expected_return / a->price;
            sel->fraction = 1.0;
            sel->units_bought = 1.0;
            sel->allocated_capital = a->price;
            sel->expected_gain = a->expected_return;

            used += a->price;
            total_ret += a->expected_return;
            risk_weighted_sum += a->price * a->risk_score;
        }

        out_result->selection_count = picked_count;
        out_result->used_capital = used;
        out_result->remaining_capital = config->budget - used;
        if (out_result->remaining_capital < 0.0 && fabs(out_result->remaining_capital) < 1e-6) {
            out_result->remaining_capital = 0.0;
        }
        out_result->total_expected_return = total_ret;
        out_result->weighted_avg_risk = (used > 0.0) ? (risk_weighted_sum / used) : 0.0;
    }

    out_result->metrics.elapsed_us = sp_timer_elapsed_us(&timer);
    out_result->metrics.aux_peak_bytes = ms.peak_bytes;
    out_result->metrics.operations = ops;
    out_result->metrics.swaps_or_writes = writes;

    snprintf(out_result->summary_explanation, sizeof(out_result->summary_explanation),
             "Dinamik Programlama algoritmasi, %zu uygun varlik ve W=%zu kapasite birimi (adim=%.0f TL) "
             "uzerinde her varligi alma/almama kararlarini karsilastirarak %zu varlikla %.2f TL maksimum "
             "0/1 getiriyi kesin olarak buldu. Kullanilan sermaye: %.2f TL, kalan: %.2f TL.",
             n, W, delta, out_result->selection_count, out_result->total_expected_return,
             out_result->used_capital, out_result->remaining_capital);

    sp_free(picked_pos);
    sp_free(dp);
    sp_bitmatrix_free(&keep);
    sp_free(items);
    return SP_OK;
}
