#ifndef SMARTPORTFOLIO_ALGORITHMS_KADANE_H
#define SMARTPORTFOLIO_ALGORITHMS_KADANE_H

#include "core/algo_trace.h"
#include "core/status.h"
#include "models/price_data.h"
#include "models/subarray_result.h"

/* Core O(n) Kadane on raw difference array. */
SpStatus sp_kadane_diffs(const double *diffs,
                         size_t len,
                         SubarrayResult *out_result,
                         AlgoTracer *tracer);

/* Maximum profit window on a historical PriceSeries with optional commissions. */
SpStatus sp_kadane_price_series(const PriceSeries *series,
                                const CommissionConfig *commission,
                                SubarrayResult *out_result,
                                AlgoTracer *tracer);

#endif /* SMARTPORTFOLIO_ALGORITHMS_KADANE_H */
