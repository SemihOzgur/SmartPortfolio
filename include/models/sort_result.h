#ifndef SMARTPORTFOLIO_MODELS_SORT_RESULT_H
#define SMARTPORTFOLIO_MODELS_SORT_RESULT_H

#include "models/portfolio_result.h"
#include <stdbool.h>
#include <stddef.h>

typedef enum {
    SORT_KEY_VOLUME = 0,
    SORT_KEY_RISK,
    SORT_KEY_EXPECTED_RETURN,
    SORT_KEY_PRICE
} AssetSortKey;

typedef enum {
    SORT_ASC = 0,
    SORT_DESC
} SortDirection;

typedef enum {
    QUICKSORT_PIVOT_MEDIAN3 = 0,
    QUICKSORT_PIVOT_RANDOM,
    QUICKSORT_PIVOT_LAST
} QuickSortPivotStrategy;

typedef struct {
    AssetSortKey           key;
    SortDirection          direction;
    QuickSortPivotStrategy pivot_strategy;
    uint64_t               seed;
    bool                   verified_sorted;
    bool                   is_stable_algorithm;
    char                   algorithm_name[64];
    char                   summary_explanation[512];
    AlgoMetrics            metrics;
} SortResult;

const char *sp_sort_key_name(AssetSortKey key);
double sp_asset_sort_value(const void *asset_ptr, AssetSortKey key);

#endif /* SMARTPORTFOLIO_MODELS_SORT_RESULT_H */
