#ifndef SMARTPORTFOLIO_MODELS_PORTFOLIO_RESULT_H
#define SMARTPORTFOLIO_MODELS_PORTFOLIO_RESULT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    double   elapsed_us;
    size_t   aux_peak_bytes;
    size_t   stack_est_bytes;
    size_t   input_bytes;
    uint64_t operations;
    uint64_t swaps_or_writes;
    uint32_t max_recursion_depth;
} AlgoMetrics;

typedef struct {
    uint32_t asset_index;
    char     symbol[16];
    char     name[64];
    double   unit_price;
    double   unit_return;
    double   risk_score;
    double   ratio_used;
    double   fraction;           /* 1.0 for 0/1; (0, 1] for fractional */
    double   units_bought;       /* fraction * effective_max_qty */
    double   allocated_capital;
    double   expected_gain;
} PortfolioSelection;

typedef struct {
    PortfolioSelection *selections;
    size_t              selection_count;
    size_t              eligible_count;
    double              total_budget;
    double              risk_limit;
    double              used_capital;
    double              remaining_capital;
    double              total_expected_return;
    double              weighted_avg_risk;
    double              scale_step;        /* DP quantization step (Delta) */
    size_t              dp_capacity_units; /* Integer DP capacity W */
    char                algorithm_name[64];
    char                summary_explanation[512];
    AlgoMetrics         metrics;
} PortfolioResult;

typedef struct {
    PortfolioResult dp_01;
    PortfolioResult greedy_01;
    PortfolioResult fractional_cost;
    PortfolioResult fractional_risk;
    double          optimality_gap_pct; /* ((DP - Greedy01) / DP) * 100 */
} PortfolioComparison;

void sp_portfolio_result_init(PortfolioResult *res);
void sp_portfolio_result_free(PortfolioResult *res);
void sp_portfolio_comparison_free(PortfolioComparison *cmp);

/* Computes optimality gap (%) between optimal 0/1 DP and 0/1 Greedy heuristic. */
double sp_compute_optimality_gap(double dp_return, double greedy_01_return);

#endif /* SMARTPORTFOLIO_MODELS_PORTFOLIO_RESULT_H */
