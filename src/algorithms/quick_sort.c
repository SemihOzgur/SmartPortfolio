#include "algorithms/quick_sort.h"
#include "algorithms/merge_sort.h"
#include "benchmark/timer.h"
#include "core/memory_tracker.h"
#include "data/prng.h"
#include <stdio.h>
#include <string.h>

typedef struct {
    AssetSortKey           key;
    SortDirection          dir;
    QuickSortPivotStrategy strategy;
    SpRng                  rng;
    uint64_t               comparisons;
    uint64_t               swaps;
    uint32_t               max_depth;
    AlgoTracer            *tracer;
} QuickCtx;

static inline bool strictly_before(const Asset *a, const Asset *b, AssetSortKey key, SortDirection dir) {
    double va = sp_asset_sort_value(a, key);
    double vb = sp_asset_sort_value(b, key);
    return (dir == SORT_ASC) ? (va < vb) : (va > vb);
}

static inline bool before_or_eq(const Asset *a, const Asset *b, AssetSortKey key, SortDirection dir) {
    double va = sp_asset_sort_value(a, key);
    double vb = sp_asset_sort_value(b, key);
    return (dir == SORT_ASC) ? (va <= vb) : (va >= vb);
}

static inline void swap_assets(Asset *items, size_t i, size_t j, QuickCtx *ctx) {
    if (i == j) {
        return;
    }
    Asset tmp = items[i];
    items[i] = items[j];
    items[j] = tmp;
    ctx->swaps++;
    if (ctx->tracer) {
        sp_tracer_push(ctx->tracer, STEP_SORT_SWAP,
                       (int64_t)i, (int64_t)j, 0,
                       sp_asset_sort_value(&items[i], ctx->key),
                       sp_asset_sort_value(&items[j], ctx->key),
                       0.0, true,
                       "Takas: [%zu] <-> [%zu]", i, j);
    }
}

static size_t select_pivot_index(Asset *items, size_t low, size_t high, QuickCtx *ctx) {
    if (ctx->strategy == QUICKSORT_PIVOT_LAST) {
        return high;
    }
    if (ctx->strategy == QUICKSORT_PIVOT_RANDOM) {
        return (size_t)sp_rng_range_u64(&ctx->rng, (uint64_t)low, (uint64_t)high);
    }
    /* Median-of-Three */
    size_t mid = low + (high - low) / 2;
    double a = sp_asset_sort_value(&items[low], ctx->key);
    double b = sp_asset_sort_value(&items[mid], ctx->key);
    double c = sp_asset_sort_value(&items[high], ctx->key);
    ctx->comparisons += 2;
    if ((a <= b && b <= c) || (c <= b && b <= a)) {
        return mid;
    }
    if ((b <= a && a <= c) || (c <= a && a <= b)) {
        return low;
    }
    return high;
}

/*
 * 3-Way Dutch National Flag Partition handles duplicate keys in O(n) while also
 * tracking the exact pivot region [lt..gt] for clean visualization.
 */
static void partition_3way(Asset *items,
                           size_t low,
                           size_t high,
                           size_t *out_lt,
                           size_t *out_gt,
                           QuickCtx *ctx) {
    size_t p_idx = select_pivot_index(items, low, high, ctx);
    double pivot_val = sp_asset_sort_value(&items[p_idx], ctx->key);

    if (ctx->tracer) {
        sp_tracer_push(ctx->tracer, STEP_SORT_PIVOT,
                       (int64_t)low, (int64_t)p_idx, (int64_t)high,
                       pivot_val, 0.0, 0.0, true,
                       "Pivot secildi: indeks=%zu (%s, deger=%.2f) aralik [%zu..%zu]",
                       p_idx, items[p_idx].symbol, pivot_val, low, high);
    }

    swap_assets(items, low, p_idx, ctx);
    Asset pivot = items[low];

    size_t lt = low;
    size_t gt = high;
    size_t i = low + 1;

    while (i <= gt) {
        ctx->comparisons++;
        if (strictly_before(&items[i], &pivot, ctx->key, ctx->dir)) {
            swap_assets(items, lt, i, ctx);
            lt++;
            i++;
        } else if (!before_or_eq(&items[i], &pivot, ctx->key, ctx->dir)) {
            swap_assets(items, i, gt, ctx);
            if (gt == 0) {
                break;
            }
            gt--;
        } else {
            i++;
        }
    }

    *out_lt = lt;
    *out_gt = gt;

    if (ctx->tracer) {
        sp_tracer_push(ctx->tracer, STEP_SORT_PARTITION,
                       (int64_t)low, (int64_t)lt, (int64_t)high,
                       pivot_val, (double)gt, 0.0, true,
                       "Partition tamam: sol [%zu..%zu], pivot [%zu..%zu], sag [%zu..%zu]",
                       low, (lt > low) ? (lt - 1) : low, lt, gt, (gt < high) ? (gt + 1) : high, high);
    }
}

/* Tail-call eliminated Quick Sort: always recurse on smaller half => O(log n) worst-case stack. */
static void quick_sort_rec(Asset *items, size_t low, size_t high, uint32_t depth, QuickCtx *ctx) {
    while (low < high) {
        if (depth > ctx->max_depth) {
            ctx->max_depth = depth;
        }
        size_t lt = 0, gt = 0;
        partition_3way(items, low, high, &lt, &gt, ctx);

        size_t left_len = (lt > low) ? (lt - low) : 0;
        size_t right_len = (high > gt) ? (high - gt) : 0;

        if (left_len < right_len) {
            if (left_len > 1) {
                quick_sort_rec(items, low, lt - 1, depth + 1, ctx);
            }
            if (right_len <= 1) {
                break;
            }
            low = gt + 1;
        } else {
            if (right_len > 1) {
                quick_sort_rec(items, gt + 1, high, depth + 1, ctx);
            }
            if (left_len <= 1) {
                break;
            }
            high = lt - 1;
        }
    }
}

SpStatus sp_quick_sort_assets(Asset *items,
                              size_t count,
                              AssetSortKey key,
                              SortDirection direction,
                              QuickSortPivotStrategy pivot_strategy,
                              uint64_t seed,
                              SortResult *out_result,
                              AlgoTracer *tracer) {
    if (!out_result) {
        return SP_ERR_INVALID_ARG;
    }
    memset(out_result, 0, sizeof(*out_result));
    out_result->key = key;
    out_result->direction = direction;
    out_result->pivot_strategy = pivot_strategy;
    out_result->seed = seed;
    out_result->is_stable_algorithm = false;

    const char *p_label = (pivot_strategy == QUICKSORT_PIVOT_MEDIAN3)
                          ? "Median-of-Three"
                          : (pivot_strategy == QUICKSORT_PIVOT_RANDOM ? "Random Pivot" : "Last Pivot");
    snprintf(out_result->algorithm_name, sizeof(out_result->algorithm_name),
             "Quick Sort (%s)", p_label);

    if (tracer) {
        sp_tracer_reset(tracer);
    }

    out_result->metrics.input_bytes = count * sizeof(Asset);

    if (!items || count < 2) {
        out_result->verified_sorted = true;
        snprintf(out_result->summary_explanation, sizeof(out_result->summary_explanation),
                 "Dizi %zu elemanli oldugu icin zaten sirali.", count);
        return SP_OK;
    }

    sp_mem_reset_run();
    SpTimer timer;
    sp_timer_start(&timer);

    QuickCtx ctx;
    memset(&ctx, 0, sizeof(ctx));
    ctx.key = key;
    ctx.dir = direction;
    ctx.strategy = pivot_strategy;
    ctx.tracer = tracer;
    sp_rng_seed(&ctx.rng, seed ? seed : 42ULL);

    quick_sort_rec(items, 0, count - 1, 1, &ctx);

    sp_timer_stop(&timer);
    SpMemStats ms = sp_mem_get_stats();

    out_result->verified_sorted = sp_verify_assets_sorted(items, count, key, direction);
    out_result->metrics.elapsed_us = sp_timer_elapsed_us(&timer);
    out_result->metrics.aux_peak_bytes = ms.peak_bytes; /* In-place: 0 heap bytes */
    out_result->metrics.stack_est_bytes = (size_t)ctx.max_depth * 80u;
    out_result->metrics.operations = ctx.comparisons;
    out_result->metrics.swaps_or_writes = ctx.swaps;
    out_result->metrics.max_recursion_depth = ctx.max_depth;

    snprintf(out_result->summary_explanation, sizeof(out_result->summary_explanation),
             "Quick Sort (%s), %zu kaydi '%s' kriterine gore yerinde (in-place, 0 byte ek heap) siraladi. "
             "Karsilastirma: %llu, Takas: %llu, Maks Ozyineleme Derinligi: %u.",
             p_label, count, sp_sort_key_name(key),
             (unsigned long long)ctx.comparisons,
             (unsigned long long)ctx.swaps,
             ctx.max_depth);

    return SP_OK;
}
