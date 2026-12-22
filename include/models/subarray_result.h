#ifndef SMARTPORTFOLIO_MODELS_SUBARRAY_RESULT_H
#define SMARTPORTFOLIO_MODELS_SUBARRAY_RESULT_H

#include "models/portfolio_result.h"
#include <stdbool.h>
#include <stddef.h>

typedef struct {
    double fixed_fee;        /* Fixed commission per buy+sell roundtrip (TL) */
    double percent_rate;     /* Percentage fee per side (e.g., 0.002 = 0.2%) */
} CommissionConfig;

typedef struct {
    size_t      diff_start;       /* L in diff array */
    size_t      diff_end;         /* R in diff array */
    size_t      buy_day;          /* L in price series */
    size_t      sell_day;         /* R + 1 in price series */
    double      buy_price;
    double      sell_price;
    double      max_diff_sum;     /* Exact max subarray sum of diffs */
    double      gross_profit;     /* p[sell_day] - p[buy_day] */
    double      net_profit;       /* Profit after commission */
    bool        is_profitable;    /* gross_profit > 0 */
    bool        valid;
    char        algorithm_name[64];
    char        summary_explanation[512];
    AlgoMetrics metrics;
} SubarrayResult;

#endif /* SMARTPORTFOLIO_MODELS_SUBARRAY_RESULT_H */
