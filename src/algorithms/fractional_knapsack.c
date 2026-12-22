#include "algorithms/fractional_knapsack.h"
#include "benchmark/timer.h"
#include "core/memory_tracker.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint32_t orig_index;
    double   ratio;
    double   max_cost;
    double   max_return;
    double   unit_price;
    double   unit_return;
    double   risk_score;
    uint32_t effective_qty;
} GreedyItem;

/* Manual bottom-up/recursive Merge Sort for Greedy candidates (no stdlib qsort). */
static void merge_sort_greedy_rec(GreedyItem *arr,
                                  GreedyItem *aux,
                                  size_t left,
                                  size_t right,
                                  uint64_t *ops,
                                  uint64_t *writes,
                                  uint32_t depth,
                                  uint32_t *max_depth) {
    if (depth > *max_depth) {
        *max_depth = depth;
    }
    if (left >= right) {
        return;
    }
    size_t mid = left + (right - left) / 2;
    merge_sort_greedy_rec(arr, aux, left, mid, ops, writes, depth + 1, max_depth);
    merge_sort_greedy_rec(arr, aux, mid + 1, right, ops, writes, depth + 1, max_depth);

    size_t i = left, j = mid + 1, k = left;
    while (i <= mid && j <= right) {
        (*ops)++;
        if (arr[i].ratio >= arr[j].ratio) {
            aux[k++] = arr[i++];
        } else {
            aux[k++] = arr[j++];
        }
        (*writes)++;
    }
    while (i <= mid) {
        aux[k++] = arr[i++];
        (*writes)++;
    }
    while (j <= right) {
        aux[k++] = arr[j++];
        (*writes)++;
    }
    for (size_t idx = left; idx <= right; ++idx) {
        arr[idx] = aux[idx];
    }
}

SpStatus sp_fractional_knapsack_solve(const AssetList *assets,
                                      const FractionalKnapsackConfig *config,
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

    const bool is_cost_ratio = (config->ratio_mode == FRACTIONAL_RATIO_RETURN_COST);
    snprintf(out_result->algorithm_name, sizeof(out_result->algorithm_name),
             "%s", is_cost_ratio
             ? "Fractional Knapsack (Greedy: Getiri/Maliyet)"
             : "Risk-Duyarli Greedy (Getiri/Risk Sezgiseli)");

    if (tracer) {
        sp_tracer_reset(tracer);
    }

    out_result->metrics.input_bytes = assets->count * sizeof(Asset);

    sp_mem_reset_run();
    SpTimer timer;
    sp_timer_start(&timer);

    GreedyItem *items = NULL;
    GreedyItem *aux = NULL;
    size_t n = 0;

    if (assets->count > 0) {
        items = (GreedyItem *)sp_malloc(assets->count * sizeof(GreedyItem));
        if (!items) {
            return SP_ERR_NO_MEMORY;
        }
        for (size_t i = 0; i < assets->count; ++i) {
            const Asset *a = &assets->items[i];
            if (a->risk_score <= config->risk_limit + 1e-9 && a->price > 0.0 && a->expected_return > 0.0) {
                uint32_t qty = (config->respect_max_quantity && a->max_quantity > 0) ? a->max_quantity : 1u;
                items[n].orig_index = (uint32_t)i;
                items[n].unit_price = a->price;
                items[n].unit_return = a->expected_return;
                items[n].risk_score = a->risk_score;
                items[n].effective_qty = qty;
                items[n].max_cost = a->price * (double)qty;
                items[n].max_return = a->expected_return * (double)qty;
                if (is_cost_ratio) {
                    items[n].ratio = a->expected_return / a->price;
                } else {
                    double safe_risk = (a->risk_score > 1e-6) ? a->risk_score : 1e-6;
                    items[n].ratio = a->expected_return / safe_risk;
                }
                n++;
            }
        }
    }

    out_result->eligible_count = n;
    uint64_t ops = 0;
    uint64_t writes = 0;
    uint32_t max_depth = 0;

    if (n > 1) {
        aux = (GreedyItem *)sp_malloc(n * sizeof(GreedyItem));
        if (!aux) {
            sp_free(items);
            return SP_ERR_NO_MEMORY;
        }
        merge_sort_greedy_rec(items, aux, 0, n - 1, &ops, &writes, 1, &max_depth);
    }

    if (tracer) {
        size_t preview = (n < 20) ? n : 20;
        for (size_t i = 0; i < preview; ++i) {
            const Asset *a = &assets->items[items[i].orig_index];
            sp_tracer_push(tracer, STEP_GREEDY_SORT_ORDER,
                           (int64_t)i, (int64_t)items[i].orig_index, (int64_t)items[i].effective_qty,
                           items[i].ratio, items[i].max_cost, items[i].max_return, true,
                           "Sira #%zu: %s | Oran=%.4f | Maks Maliyet=%.0f TL",
                           i + 1, a->symbol, items[i].ratio, items[i].max_cost);
        }
    }

    typedef struct {
        size_t idx;
        double fraction;
        double alloc;
        double gain;
    } TempPick;

    TempPick *picks = (n > 0) ? (TempPick *)sp_malloc(n * sizeof(TempPick)) : NULL;
    if (n > 0 && !picks) {
        sp_free(aux);
        sp_free(items);
        return SP_ERR_NO_MEMORY;
    }

    size_t pick_count = 0;
    double rem_budget = config->budget;
    double total_ret = 0.0;
    double used_cap = 0.0;

    for (size_t i = 0; i < n && rem_budget > 1e-9; ++i) {
        ops++;
        double frac = 1.0;
        double alloc = items[i].max_cost;
        if (alloc > rem_budget) {
            frac = rem_budget / items[i].max_cost;
            alloc = rem_budget;
        }
        double gain = items[i].max_return * frac;
        rem_budget -= alloc;
        if (rem_budget < 0.0 && fabs(rem_budget) < 1e-6) {
            rem_budget = 0.0;
        }
        used_cap += alloc;
        total_ret += gain;
        picks[pick_count].idx = i;
        picks[pick_count].fraction = frac;
        picks[pick_count].alloc = alloc;
        picks[pick_count].gain = gain;
        pick_count++;
        writes++;

        if (tracer) {
            const Asset *a = &assets->items[items[i].orig_index];
            sp_tracer_push(tracer, STEP_GREEDY_PICK,
                           (int64_t)items[i].orig_index, (int64_t)i, (int64_t)pick_count,
                           frac * 100.0, alloc, gain, (frac < 0.999999),
                           "%s: %%%.1f alindi (%.0f TL -> +%.1f TL, kalan: %.0f TL)",
                           a->symbol, frac * 100.0, alloc, gain, rem_budget);
        }
    }

    sp_timer_stop(&timer);
    SpMemStats ms = sp_mem_get_stats();

    if (pick_count > 0) {
        out_result->selections = (PortfolioSelection *)calloc(pick_count, sizeof(PortfolioSelection));
        if (!out_result->selections) {
            sp_free(picks);
            sp_free(aux);
            sp_free(items);
            return SP_ERR_NO_MEMORY;
        }
        double risk_wsum = 0.0;
        for (size_t k = 0; k < pick_count; ++k) {
            const GreedyItem *gi = &items[picks[k].idx];
            const Asset *a = &assets->items[gi->orig_index];
            PortfolioSelection *sel = &out_result->selections[k];
            sel->asset_index = gi->orig_index;
            snprintf(sel->symbol, sizeof(sel->symbol), "%s", a->symbol);
            snprintf(sel->name, sizeof(sel->name), "%s", a->name);
            sel->unit_price = gi->unit_price;
            sel->unit_return = gi->unit_return;
            sel->risk_score = gi->risk_score;
            sel->ratio_used = gi->ratio;
            sel->fraction = picks[k].fraction;
            sel->units_bought = picks[k].fraction * (double)gi->effective_qty;
            sel->allocated_capital = picks[k].alloc;
            sel->expected_gain = picks[k].gain;
            risk_wsum += picks[k].alloc * gi->risk_score;
        }
        out_result->selection_count = pick_count;
        out_result->used_capital = used_cap;
        out_result->remaining_capital = rem_budget;
        out_result->total_expected_return = total_ret;
        out_result->weighted_avg_risk = (used_cap > 0.0) ? (risk_wsum / used_cap) : 0.0;
    }

    out_result->metrics.elapsed_us = sp_timer_elapsed_us(&timer);
    out_result->metrics.aux_peak_bytes = ms.peak_bytes;
    out_result->metrics.stack_est_bytes = (size_t)max_depth * 64u;
    out_result->metrics.operations = ops;
    out_result->metrics.swaps_or_writes = writes;
    out_result->metrics.max_recursion_depth = max_depth;

    if (is_cost_ratio) {
        snprintf(out_result->summary_explanation, sizeof(out_result->summary_explanation),
                 "Klasik Fractional Knapsack (Greedy), varliklari Getiri/Maliyet oranina gore siraladi "
                 "ve kesirli alim ile %zu varliga %.2f TL dagitarak %.2f TL kesin kesirli optimal getiri elde etti.",
                 out_result->selection_count, out_result->used_capital, out_result->total_expected_return);
    } else {
        snprintf(out_result->summary_explanation, sizeof(out_result->summary_explanation),
                 "Risk-Duyarli Greedy sezgiseli, varliklari Getiri/Risk oranina gore onceliklendirdi "
                 "ve %zu varliga %.2f TL dagitarak %.2f TL getiri (ort. risk %.1f) uretti. Not: Bu oran "
                 "klasik sermaye-verimliligi optimali degil, risk-ayarli bir sezgiseldir.",
                 out_result->selection_count, out_result->used_capital,
                 out_result->total_expected_return, out_result->weighted_avg_risk);
    }

    sp_free(picks);
    sp_free(aux);
    sp_free(items);
    return SP_OK;
}
