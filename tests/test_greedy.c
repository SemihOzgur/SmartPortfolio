#include "test_common.h"
#include "algorithms/fractional_knapsack.h"
#include "algorithms/greedy_01.h"
#include "algorithms/knapsack_dp.h"
#include <stdio.h>
#include <string.h>

static Asset make_asset(uint32_t id, const char *sym, double price, double ret, double risk, uint32_t max_qty) {
    Asset a;
    memset(&a, 0, sizeof(a));
    a.id = id;
    snprintf(a.symbol, sizeof(a.symbol), "%s", sym);
    snprintf(a.name, sizeof(a.name), "%s Asset", sym);
    a.price = price;
    a.expected_return = ret;
    a.risk_score = risk;
    a.volume = 50000.0;
    a.max_quantity = max_qty;
    return a;
}

static void test_fractional_partial_last_asset(void) {
    AssetList list;
    sp_asset_list_init(&list);
    Asset a = make_asset(1, "A", 400, 200, 20, 1); /* ratio 0.50 */
    Asset b = make_asset(2, "B", 600, 180, 15, 1); /* ratio 0.30 */
    Asset c = make_asset(3, "C", 500, 50,  10, 1); /* ratio 0.10 */
    sp_asset_list_push(&list, &a);
    sp_asset_list_push(&list, &b);
    sp_asset_list_push(&list, &c);

    FractionalKnapsackConfig cfg = {
        .budget = 700.0,
        .risk_limit = 100.0,
        .ratio_mode = FRACTIONAL_RATIO_RETURN_COST,
        .respect_max_quantity = false
    };
    PortfolioResult res;
    sp_portfolio_result_init(&res);

    ASSERT_EQ_INT(sp_fractional_knapsack_solve(&list, &cfg, &res, NULL), SP_OK);
    ASSERT_NO_AUX_LEAK();
    ASSERT_EQ_INT(res.selection_count, 2);
    ASSERT_NEAR(res.selections[0].fraction, 1.0, 1e-9);
    ASSERT_NEAR(res.selections[1].fraction, 0.5, 1e-9);
    ASSERT_NEAR(res.total_expected_return, 290.0, 1e-9);
    ASSERT_NEAR(res.remaining_capital, 0.0, 1e-9);

    sp_portfolio_result_free(&res);
    sp_asset_list_free(&list);
}

static void test_zero_cost_safety_and_unexhausted_budget(void) {
    AssetList list;
    sp_asset_list_init(&list);
    Asset bad = make_asset(1, "ZERO", 0.0, 100.0, 10.0, 1); /* Must be ignored safely (no div by 0) */
    Asset ok  = make_asset(2, "GOOD", 200.0, 50.0, 10.0, 1);
    sp_asset_list_push(&list, &bad);
    sp_asset_list_push(&list, &ok);

    FractionalKnapsackConfig cfg = {
        .budget = 1000.0,
        .risk_limit = 100.0,
        .ratio_mode = FRACTIONAL_RATIO_RETURN_COST,
        .respect_max_quantity = false
    };
    PortfolioResult res;
    sp_portfolio_result_init(&res);

    ASSERT_EQ_INT(sp_fractional_knapsack_solve(&list, &cfg, &res, NULL), SP_OK);
    ASSERT_NO_AUX_LEAK();
    ASSERT_EQ_INT(res.selection_count, 1);
    ASSERT_NEAR(res.used_capital, 200.0, 1e-9);
    ASSERT_NEAR(res.remaining_capital, 800.0, 1e-9);
    ASSERT_NEAR(res.total_expected_return, 50.0, 1e-9);

    sp_portfolio_result_free(&res);
    sp_asset_list_free(&list);
}

static void test_return_risk_vs_return_cost_distinction(void) {
    AssetList list;
    sp_asset_list_init(&list);
    /* A: high return/cost (0.40) but very high risk (80 -> ret/risk=5) */
    Asset a = make_asset(1, "RISKY", 1000, 400, 80, 1);
    /* B: lower return/cost (0.20) but very low risk (5 -> ret/risk=40) */
    Asset b = make_asset(2, "SAFE",  1000, 200,  5, 1);
    sp_asset_list_push(&list, &a);
    sp_asset_list_push(&list, &b);

    FractionalKnapsackConfig c_cost = { 1000.0, 100.0, FRACTIONAL_RATIO_RETURN_COST, false };
    FractionalKnapsackConfig c_risk = { 1000.0, 100.0, FRACTIONAL_RATIO_RETURN_RISK, false };

    PortfolioResult r_cost, r_risk;
    sp_portfolio_result_init(&r_cost);
    sp_portfolio_result_init(&r_risk);

    ASSERT_EQ_INT(sp_fractional_knapsack_solve(&list, &c_cost, &r_cost, NULL), SP_OK);
    ASSERT_EQ_INT(sp_fractional_knapsack_solve(&list, &c_risk, &r_risk, NULL), SP_OK);
    ASSERT_TRUE(strcmp(r_cost.selections[0].symbol, "RISKY") == 0);
    ASSERT_TRUE(strcmp(r_risk.selections[0].symbol, "SAFE") == 0);
    ASSERT_TRUE(r_cost.total_expected_return > r_risk.total_expected_return);
    ASSERT_TRUE(r_risk.weighted_avg_risk < r_cost.weighted_avg_risk);

    sp_portfolio_result_free(&r_cost);
    sp_portfolio_result_free(&r_risk);
    sp_asset_list_free(&list);
}

static void test_optimality_gap_dp_vs_greedy01(void) {
    AssetList list;
    sp_asset_list_init(&list);
    /* Budget=1000: A=(600, 300, ratio 0.5), B=(500, 220, ratio 0.44), C=(500, 220, ratio 0.44) */
    Asset a = make_asset(1, "A", 600, 300, 20, 1);
    Asset b = make_asset(2, "B", 500, 220, 20, 1);
    Asset c = make_asset(3, "C", 500, 220, 20, 1);
    sp_asset_list_push(&list, &a);
    sp_asset_list_push(&list, &b);
    sp_asset_list_push(&list, &c);

    PortfolioComparison cmp;
    memset(&cmp, 0, sizeof(cmp));
    ASSERT_EQ_INT(sp_portfolio_compare_all(&list, 1000.0, 100.0, 10.0, false, &cmp), SP_OK);

    /* DP picks B+C = 440; Greedy 0/1 picks A = 300; Fractional picks A + 4/5 B = 476 */
    ASSERT_NEAR(cmp.dp_01.total_expected_return, 440.0, 1e-6);
    ASSERT_NEAR(cmp.greedy_01.total_expected_return, 300.0, 1e-6);
    ASSERT_NEAR(cmp.fractional_cost.total_expected_return, 476.0, 1e-6);

    double expected_gap = ((440.0 - 300.0) / 440.0) * 100.0;
    ASSERT_NEAR(cmp.optimality_gap_pct, expected_gap, 1e-6);

    sp_portfolio_comparison_free(&cmp);
    sp_asset_list_free(&list);
}

int main(void) {
    printf("=== test_greedy ===\n");
    RUN_TEST(test_fractional_partial_last_asset);
    RUN_TEST(test_zero_cost_safety_and_unexhausted_budget);
    RUN_TEST(test_return_risk_vs_return_cost_distinction);
    RUN_TEST(test_optimality_gap_dp_vs_greedy01);
    TEST_SUMMARY("test_greedy");
}
