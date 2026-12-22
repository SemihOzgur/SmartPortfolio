#ifndef SMARTPORTFOLIO_ALGORITHMS_GREEDY_01_H
#define SMARTPORTFOLIO_ALGORITHMS_GREEDY_01_H

#include "core/algo_trace.h"
#include "core/status.h"
#include "models/asset.h"
#include "models/portfolio_result.h"

typedef struct {
    double budget;
    double risk_limit;
} Greedy01Config;

/*
 * 0/1 Knapsack Greedy Heuristic:
 * Sorts eligible assets by expected_return / price descending, then picks whole
 * items (x_i in {0, 1}) that fit in remaining budget. Used for fair optimality-gap
 * comparison against exact 0/1 DP.
 */
SpStatus sp_greedy_01_solve(const AssetList *assets,
                            const Greedy01Config *config,
                            PortfolioResult *out_result,
                            AlgoTracer *tracer);

/* Runs all portfolio optimization models on the exact same dataset and budget. */
SpStatus sp_portfolio_compare_all(const AssetList *assets,
                                  double budget,
                                  double risk_limit,
                                  double dp_scale_step,
                                  bool fractional_respect_qty,
                                  PortfolioComparison *out_cmp);

#endif /* SMARTPORTFOLIO_ALGORITHMS_GREEDY_01_H */
