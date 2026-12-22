#ifndef SMARTPORTFOLIO_ALGORITHMS_MERGE_SORT_H
#define SMARTPORTFOLIO_ALGORITHMS_MERGE_SORT_H

#include "core/algo_trace.h"
#include "core/status.h"
#include "models/asset.h"
#include "models/sort_result.h"

/* Stable O(n log n) Merge Sort on Asset array. */
SpStatus sp_merge_sort_assets(Asset *items,
                              size_t count,
                              AssetSortKey key,
                              SortDirection direction,
                              SortResult *out_result,
                              AlgoTracer *tracer);

bool sp_verify_assets_sorted(const Asset *items,
                             size_t count,
                             AssetSortKey key,
                             SortDirection direction);

#endif /* SMARTPORTFOLIO_ALGORITHMS_MERGE_SORT_H */
