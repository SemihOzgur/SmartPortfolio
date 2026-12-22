#ifndef SMARTPORTFOLIO_ALGORITHMS_FRACTIONAL_KNAPSACK_H
#define SMARTPORTFOLIO_ALGORITHMS_FRACTIONAL_KNAPSACK_H

#include "core/algo_trace.h"
#include "core/status.h"
#include "models/asset.h"
#include "models/portfolio_result.h"
#include <stdbool.h>

typedef enum {
    FRACTIONAL_RATIO_RETURN_COST = 0, /* Classic optimal Fractional Knapsack (v_i / p_i) */
    FRACTIONAL_RATIO_RETURN_RISK = 1  /* Risk-aware Greedy heuristic (v_i / risk_i) */
} FractionalRatioMode;

typedef struct {
    double              budget;
    double              risk_limit;
    FractionalRatioMode ratio_mode;
    bool                respect_max_quantity; /* false => unit cap = 1 for fair comparison with 0/1 */
} FractionalKnapsackConfig;

SpStatus sp_fractional_knapsack_solve(const AssetList *assets,
                                      const FractionalKnapsackConfig *config,
                                      PortfolioResult *out_result,
                                      AlgoTracer *tracer);

#endif /* SMARTPORTFOLIO_ALGORITHMS_FRACTIONAL_KNAPSACK_H */
