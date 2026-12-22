#include "algorithms/greedy_01.h"
#include "algorithms/fractional_knapsack.h"
#include "algorithms/knapsack_dp.h"
#include "benchmark/timer.h"
#include "core/memory_tracker.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint32_t orig_index;
    double   ratio;
    double   price;
    double   expected_return;
    double   risk_score;
} Greedy01Item;

static void merge_sort_g01(Greedy01Item *arr,
                           Greedy01Item *aux,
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
    merge_sort_g01(arr, aux, left, mid, ops, writes, depth + 1, max_depth);
    merge_sort_g01(arr, aux, mid + 1, right, ops, writes, depth + 1, max_depth);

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

SpStatus sp_greedy_01_solve(const AssetList *assets,
                            const Greedy01Config *config,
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
             "0/1 Greedy Sezgiseli (Getiri/Maliyet)");

    if (tracer) {
        sp_tracer_reset(tracer);
    }

    out_result->metrics.input_bytes = assets->count * sizeof(Asset);

    sp_mem_reset_run();
    SpTimer timer;
    sp_timer_start(&timer);

    Greedy01Item *items = NULL;
    Greedy01Item *aux = NULL;
    size_t n = 0;

    if (assets->count > 0) {
        items = (Greedy01Item *)sp_malloc(assets->count * sizeof(Greedy01Item));
        if (!items) {
            return SP_ERR_NO_MEMORY;
        }
        for (size_t i = 0; i < assets->count; ++i) {
            const Asset *a = &assets->items[i];
            if (a->risk_score <= config->risk_limit + 1e-9 && a->price > 0.0 && a->expected_return > 0.0) {
                items[n].orig_index = (uint32_t)i;
                items[n].price = a->price;
                items[n].expected_return = a->expected_return;
                items[n].risk_score = a->risk_score;
                items[n].ratio = a->expected_return / a->price;
                n++;
            }
        }
    }

    out_result->eligible_count = n;
    uint64_t ops = 0;
    uint64_t writes = 0;
    uint32_t max_depth = 0;

    if (n > 1) {
        aux = (Greedy01Item *)sp_malloc(n * sizeof(Greedy01Item));
        if (!aux) {
            sp_free(items);
            return SP_ERR_NO_MEMORY;
        }
        merge_sort_g01(items, aux, 0, n - 1, &ops, &writes, 1, &max_depth);
    }

    size_t *picked_idx = (n > 0) ? (size_t *)sp_malloc(n * sizeof(size_t)) : NULL;
    if (n > 0 && !picked_idx) {
        sp_free(aux);
        sp_free(items);
        return SP_ERR_NO_MEMORY;
    }

    size_t pick_count = 0;
    double rem_budget = config->budget;
    double used_cap = 0.0;
    double total_ret = 0.0;

    for (size_t i = 0; i < n; ++i) {
        ops++;
        const Asset *a = &assets->items[items[i].orig_index];
        if (items[i].price <= rem_budget + 1e-9) {
            picked_idx[pick_count++] = i;
            rem_budget -= items[i].price;
            if (rem_budget < 0.0 && fabs(rem_budget) < 1e-6) {
                rem_budget = 0.0;
            }
            used_cap += items[i].price;
            total_ret += items[i].expected_return;
            writes++;
            if (tracer) {
                sp_tracer_push(tracer, STEP_GREEDY_PICK,
                               (int64_t)items[i].orig_index, (int64_t)i, (int64_t)pick_count,
                               items[i].ratio, items[i].price, items[i].expected_return, true,
                               "%s SECILDI (Oran=%.4f, Maliyet=%.0f TL, Kalan=%.0f TL)",
                               a->symbol, items[i].ratio, items[i].price, rem_budget);
            }
        } else if (tracer) {
            sp_tracer_push(tracer, STEP_GREEDY_SKIP,
                           (int64_t)items[i].orig_index, (int64_t)i, 0,
                           items[i].ratio, items[i].price, rem_budget, false,
                           "%s ATLANDI (Maliyet=%.0f TL > Kalan=%.0f TL)",
                           a->symbol, items[i].price, rem_budget);
        }
    }

    sp_timer_stop(&timer);
    SpMemStats ms = sp_mem_get_stats();

    if (pick_count > 0) {
        out_result->selections = (PortfolioSelection *)calloc(pick_count, sizeof(PortfolioSelection));
        if (!out_result->selections) {
            sp_free(picked_idx);
            sp_free(aux);
            sp_free(items);
            return SP_ERR_NO_MEMORY;
        }
        double risk_wsum = 0.0;
        for (size_t k = 0; k < pick_count; ++k) {
            const Greedy01Item *gi = &items[picked_idx[k]];
            const Asset *a = &assets->items[gi->orig_index];
            PortfolioSelection *sel = &out_result->selections[k];
            sel->asset_index = gi->orig_index;
            snprintf(sel->symbol, sizeof(sel->symbol), "%s", a->symbol);
            snprintf(sel->name, sizeof(sel->name), "%s", a->name);
            sel->unit_price = gi->price;
            sel->unit_return = gi->expected_return;
            sel->risk_score = gi->risk_score;
            sel->ratio_used = gi->ratio;
            sel->fraction = 1.0;
            sel->units_bought = 1.0;
            sel->allocated_capital = gi->price;
            sel->expected_gain = gi->expected_return;
            risk_wsum += gi->price * gi->risk_score;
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

    snprintf(out_result->summary_explanation, sizeof(out_result->summary_explanation),
             "0/1 Greedy sezgiseli, varliklari Getiri/Maliyet oranina gore siralayip kalan butceye siganlari "
             "tam birim olarak secti: %zu varlik, %.2f TL kullanim, %.2f TL getiri. Kesirli alim olmadigindan "
             "bazi veri setlerinde Dinamik Programlama optimalinin gerisinde kalabilir.",
             out_result->selection_count, out_result->used_capital, out_result->total_expected_return);

    sp_free(picked_idx);
    sp_free(aux);
    sp_free(items);
    return SP_OK;
}

SpStatus sp_portfolio_compare_all(const AssetList *assets,
                                  double budget,
                                  double risk_limit,
                                  double dp_scale_step,
                                  bool fractional_respect_qty,
                                  PortfolioComparison *out_cmp) {
    if (!assets || !out_cmp) {
        return SP_ERR_INVALID_ARG;
    }
    sp_portfolio_comparison_free(out_cmp);

    KnapsackDpConfig dp_cfg = {
        .budget = budget,
        .risk_limit = risk_limit,
        .scale_step = dp_scale_step,
        .max_dp_units = 200000u
    };
    SpStatus st = sp_knapsack_dp_solve(assets, &dp_cfg, &out_cmp->dp_01, NULL);
    if (st != SP_OK) {
        return st;
    }

    Greedy01Config g01_cfg = {
        .budget = budget,
        .risk_limit = risk_limit
    };
    st = sp_greedy_01_solve(assets, &g01_cfg, &out_cmp->greedy_01, NULL);
    if (st != SP_OK) {
        sp_portfolio_comparison_free(out_cmp);
        return st;
    }

    FractionalKnapsackConfig fc_cfg = {
        .budget = budget,
        .risk_limit = risk_limit,
        .ratio_mode = FRACTIONAL_RATIO_RETURN_COST,
        .respect_max_quantity = fractional_respect_qty
    };
    st = sp_fractional_knapsack_solve(assets, &fc_cfg, &out_cmp->fractional_cost, NULL);
    if (st != SP_OK) {
        sp_portfolio_comparison_free(out_cmp);
        return st;
    }

    FractionalKnapsackConfig fr_cfg = {
        .budget = budget,
        .risk_limit = risk_limit,
        .ratio_mode = FRACTIONAL_RATIO_RETURN_RISK,
        .respect_max_quantity = fractional_respect_qty
    };
    st = sp_fractional_knapsack_solve(assets, &fr_cfg, &out_cmp->fractional_risk, NULL);
    if (st != SP_OK) {
        sp_portfolio_comparison_free(out_cmp);
        return st;
    }

    out_cmp->optimality_gap_pct = sp_compute_optimality_gap(
        out_cmp->dp_01.total_expected_return,
        out_cmp->greedy_01.total_expected_return
    );
    return SP_OK;
}
