#ifndef SMARTPORTFOLIO_ALGORITHMS_DIVIDE_CONQUER_H
#define SMARTPORTFOLIO_ALGORITHMS_DIVIDE_CONQUER_H

#include "core/algo_trace.h"
#include "core/status.h"
#include "models/price_data.h"
#include "models/subarray_result.h"

/* Core O(n log n) Divide & Conquer maximum subarray on raw difference array. */
SpStatus sp_divide_conquer_diffs(const double *diffs,
                                 size_t len,
                                 SubarrayResult *out_result,
                                 AlgoTracer *tracer);

/* Maximum profit window on a historical PriceSeries with optional commissions. */
SpStatus sp_divide_conquer_price_series(const PriceSeries *series,
                                        const CommissionConfig *commission,
                                        SubarrayResult *out_result,
                                        AlgoTracer *tracer);

#endif /* SMARTPORTFOLIO_ALGORITHMS_DIVIDE_CONQUER_H */
