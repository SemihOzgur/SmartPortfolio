#include "algorithms/merge_sort.h"
#include "benchmark/timer.h"
#include "core/memory_tracker.h"
#include <stdio.h>
#include <string.h>

typedef struct {
    AssetSortKey  key;
    SortDirection dir;
    uint64_t      comparisons;
    uint64_t      writes;
    uint32_t      max_depth;
    AlgoTracer   *tracer;
} MergeCtx;

static inline bool comes_before_or_equal(const Asset *a, const Asset *b, AssetSortKey key, SortDirection dir) {
    double va = sp_asset_sort_value(a, key);
    double vb = sp_asset_sort_value(b, key);
    return (dir == SORT_ASC) ? (va <= vb) : (va >= vb);
}

static void merge_ranges(Asset *items,
                         Asset *aux,
                         size_t left,
                         size_t mid,
                         size_t right,
                         MergeCtx *ctx) {
    size_t i = left;
    size_t j = mid + 1;
    size_t k = left;

    while (i <= mid && j <= right) {
        ctx->comparisons++;
        /* <= preserves stability (left half element precedes equal right half element) */
        if (comes_before_or_equal(&items[i], &items[j], ctx->key, ctx->dir)) {
            aux[k++] = items[i++];
        } else {
            aux[k++] = items[j++];
        }
        ctx->writes++;
    }
    while (i <= mid) {
        aux[k++] = items[i++];
        ctx->writes++;
    }
    while (j <= right) {
        aux[k++] = items[j++];
        ctx->writes++;
    }

    for (size_t idx = left; idx <= right; ++idx) {
        items[idx] = aux[idx];
        ctx->writes++;
    }

    if (ctx->tracer) {
        sp_tracer_push(ctx->tracer, STEP_SORT_MERGE,
                       (int64_t)left, (int64_t)mid, (int64_t)right,
                       sp_asset_sort_value(&items[left], ctx->key),
                       sp_asset_sort_value(&items[right], ctx->key),
                       0.0, true,
                       "Merge [%zu..%zu] + [%zu..%zu] -> sirali [%zu..%zu]",
                       left, mid, mid + 1, right, left, right);
    }
}

static void merge_sort_rec(Asset *items,
                           Asset *aux,
                           size_t left,
                           size_t right,
                           uint32_t depth,
                           MergeCtx *ctx) {
    if (depth > ctx->max_depth) {
        ctx->max_depth = depth;
    }
    if (left >= right) {
        return;
    }

    size_t mid = left + (right - left) / 2;
    if (ctx->tracer) {
        sp_tracer_push(ctx->tracer, STEP_SORT_SPLIT,
                       (int64_t)left, (int64_t)mid, (int64_t)right,
                       (double)depth, 0.0, 0.0, true,
                       "Bol [%zu..%zu] -> [%zu..%zu] ve [%zu..%zu]",
                       left, right, left, mid, mid + 1, right);
    }

    merge_sort_rec(items, aux, left, mid, depth + 1, ctx);
    merge_sort_rec(items, aux, mid + 1, right, depth + 1, ctx);
    merge_ranges(items, aux, left, mid, right, ctx);
}

bool sp_verify_assets_sorted(const Asset *items,
                             size_t count,
                             AssetSortKey key,
                             SortDirection direction) {
    if (!items || count < 2) {
        return true;
    }
    for (size_t i = 1; i < count; ++i) {
        double prev = sp_asset_sort_value(&items[i - 1], key);
        double curr = sp_asset_sort_value(&items[i], key);
        if (direction == SORT_ASC && prev > curr) {
            return false;
        }
        if (direction == SORT_DESC && prev < curr) {
            return false;
        }
    }
    return true;
}

SpStatus sp_merge_sort_assets(Asset *items,
                              size_t count,
                              AssetSortKey key,
                              SortDirection direction,
                              SortResult *out_result,
                              AlgoTracer *tracer) {
    if (!out_result) {
        return SP_ERR_INVALID_ARG;
    }
    memset(out_result, 0, sizeof(*out_result));
    out_result->key = key;
    out_result->direction = direction;
    out_result->is_stable_algorithm = true;
    snprintf(out_result->algorithm_name, sizeof(out_result->algorithm_name),
             "Merge Sort (O(n log n), Kararli)");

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

    Asset *aux = (Asset *)sp_malloc(count * sizeof(Asset));
    if (!aux) {
        return SP_ERR_NO_MEMORY;
    }

    MergeCtx ctx = { key, direction, 0, 0, 0, tracer };
    merge_sort_rec(items, aux, 0, count - 1, 1, &ctx);

    sp_free(aux);
    sp_timer_stop(&timer);
    SpMemStats ms = sp_mem_get_stats();

    out_result->verified_sorted = sp_verify_assets_sorted(items, count, key, direction);
    out_result->metrics.elapsed_us = sp_timer_elapsed_us(&timer);
    out_result->metrics.aux_peak_bytes = ms.peak_bytes;
    out_result->metrics.stack_est_bytes = (size_t)ctx.max_depth * 64u;
    out_result->metrics.operations = ctx.comparisons;
    out_result->metrics.swaps_or_writes = ctx.writes;
    out_result->metrics.max_recursion_depth = ctx.max_depth;

    snprintf(out_result->summary_explanation, sizeof(out_result->summary_explanation),
             "Merge Sort, %zu kaydi '%s' kriterine gore %s sirada kararli (stable) olarak siraladi. "
             "Karsilastirma: %llu, Yazma: %llu, Ek Bellek: %.1f KB.",
             count, sp_sort_key_name(key),
             (direction == SORT_ASC) ? "artan" : "azalan",
             (unsigned long long)ctx.comparisons,
             (unsigned long long)ctx.writes,
             (double)ms.peak_bytes / 1024.0);

    return SP_OK;
}
