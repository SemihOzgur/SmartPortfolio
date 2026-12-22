#ifndef SMARTPORTFOLIO_ALGORITHMS_KNAPSACK_DP_H
#define SMARTPORTFOLIO_ALGORITHMS_KNAPSACK_DP_H

#include "core/algo_trace.h"
#include "core/status.h"
#include "models/asset.h"
#include "models/portfolio_result.h"

typedef struct {
    double budget;
    double risk_limit;         /* Eligibility threshold: asset.risk_score <= risk_limit */
    double scale_step;         /* 0.0 => auto quantization step keeping W <= max_dp_units */
    size_t max_dp_units;       /* Safety cap for W (0 => default 200000) */
} KnapsackDpConfig;

/*
 * 0/1 Knapsack Bottom-Up Dynamic Programming.
 * Uses 1D O(W) value array + compact 1-bit/cell BitMatrix for exact backtracking.
 * When tracer != NULL, records real DP transitions and backtracking decisions.
 */
SpStatus sp_knapsack_dp_solve(const AssetList *assets,
                              const KnapsackDpConfig *config,
                              PortfolioResult *out_result,
                              AlgoTracer *tracer);

#endif /* SMARTPORTFOLIO_ALGORITHMS_KNAPSACK_DP_H */
