#ifndef SMARTPORTFOLIO_ALGORITHMS_QUICK_SORT_H
#define SMARTPORTFOLIO_ALGORITHMS_QUICK_SORT_H

#include "core/algo_trace.h"
#include "core/status.h"
#include "models/asset.h"
#include "models/sort_result.h"

/* In-place Quick Sort on Asset array with selectable pivot strategy and O(log n) stack guard. */
SpStatus sp_quick_sort_assets(Asset *items,
                              size_t count,
                              AssetSortKey key,
                              SortDirection direction,
                              QuickSortPivotStrategy pivot_strategy,
                              uint64_t seed,
                              SortResult *out_result,
                              AlgoTracer *tracer);

#endif /* SMARTPORTFOLIO_ALGORITHMS_QUICK_SORT_H */
