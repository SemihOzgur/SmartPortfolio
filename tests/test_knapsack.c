#include "test_common.h"
#include "algorithms/knapsack_dp.h"
#include "core/algo_trace.h"
#include "data/generator.h"
#include <stdio.h>
#include <string.h>

static Asset make_asset(uint32_t id, const char *sym, double price, double ret, double risk) {
    Asset a;
    memset(&a, 0, sizeof(a));
    a.id = id;
    snprintf(a.symbol, sizeof(a.symbol), "%s", sym);
    snprintf(a.name, sizeof(a.name), "%s Name", sym);
    a.price = price;
    a.expected_return = ret;
    a.risk_score = risk;
    a.volume = 100000.0;
    a.max_quantity = 1;
    return a;
}

/* Independent brute-force solver for n <= 16 to mathematically verify DP optimality. */
static double brute_force_01(const AssetList *list, double budget, double risk_limit) {
    double best = 0.0;
    size_t n = list->count;
    uint32_t total_masks = (1u << n);
    for (uint32_t mask = 0; mask < total_masks; ++mask) {
        double cost = 0.0, val = 0.0;
        bool valid = true;
        for (size_t i = 0; i < n; ++i) {
            if (mask & (1u << i)) {
                if (list->items[i].risk_score > risk_limit + 1e-9) {
                    valid = false;
                    break;
                }
                cost += list->items[i].price;
                val += list->items[i].expected_return;
            }
        }
        if (valid && cost <= budget + 1e-9 && val > best) {
            best = val;
        }
    }
    return best;
}

static void test_insufficient_budget(void) {
    AssetList list;
    sp_asset_list_init(&list);
    Asset a = make_asset(1, "A", 5000, 1000, 20);
    Asset b = make_asset(2, "B", 8000, 2000, 25);
    sp_asset_list_push(&list, &a);
    sp_asset_list_push(&list, &b);

    KnapsackDpConfig cfg = { .budget = 2000.0, .risk_limit = 100.0, .scale_step = 1.0, .max_dp_units = 100000 };
    PortfolioResult res;
    sp_portfolio_result_init(&res);

    ASSERT_EQ_INT(sp_knapsack_dp_solve(&list, &cfg, &res, NULL), SP_OK);
    ASSERT_NO_AUX_LEAK();
    ASSERT_EQ_INT(res.selection_count, 0);
    ASSERT_NEAR(res.total_expected_return, 0.0, 1e-9);
    ASSERT_NEAR(res.remaining_capital, 2000.0, 1e-9);

    sp_portfolio_result_free(&res);
    sp_asset_list_free(&list);
}

static void test_single_asset(void) {
    AssetList list;
    sp_asset_list_init(&list);
    Asset a = make_asset(1, "THYAO", 1500, 350, 30);
    sp_asset_list_push(&list, &a);

    KnapsackDpConfig cfg = { .budget = 2000.0, .risk_limit = 50.0, .scale_step = 1.0, .max_dp_units = 100000 };
    PortfolioResult res;
    sp_portfolio_result_init(&res);

    ASSERT_EQ_INT(sp_knapsack_dp_solve(&list, &cfg, &res, NULL), SP_OK);
    ASSERT_NO_AUX_LEAK();
    ASSERT_EQ_INT(res.selection_count, 1);
    ASSERT_NEAR(res.total_expected_return, 350.0, 1e-9);
    ASSERT_NEAR(res.used_capital, 1500.0, 1e-9);
    ASSERT_NEAR(res.remaining_capital, 500.0, 1e-9);

    sp_portfolio_result_free(&res);
    sp_asset_list_free(&list);
}

static void test_all_assets_selected(void) {
    AssetList list;
    sp_asset_list_init(&list);
    Asset a = make_asset(1, "A", 100, 30, 10);
    Asset b = make_asset(2, "B", 200, 70, 20);
    Asset c = make_asset(3, "C", 300, 90, 30);
    sp_asset_list_push(&list, &a);
    sp_asset_list_push(&list, &b);
    sp_asset_list_push(&list, &c);

    KnapsackDpConfig cfg = { .budget = 1000.0, .risk_limit = 50.0, .scale_step = 1.0, .max_dp_units = 100000 };
    PortfolioResult res;
    sp_portfolio_result_init(&res);

    ASSERT_EQ_INT(sp_knapsack_dp_solve(&list, &cfg, &res, NULL), SP_OK);
    ASSERT_NO_AUX_LEAK();
    ASSERT_EQ_INT(res.selection_count, 3);
    ASSERT_NEAR(res.total_expected_return, 190.0, 1e-9);
    ASSERT_NEAR(res.used_capital, 600.0, 1e-9);

    sp_portfolio_result_free(&res);
    sp_asset_list_free(&list);
}

static void test_same_cost_and_zero_return(void) {
    AssetList list;
    sp_asset_list_init(&list);
    Asset a = make_asset(1, "LOW",  500, 0,   10);
    Asset b = make_asset(2, "MID",  500, 120, 10);
    Asset c = make_asset(3, "HIGH", 500, 250, 10);
    sp_asset_list_push(&list, &a);
    sp_asset_list_push(&list, &b);
    sp_asset_list_push(&list, &c);

    KnapsackDpConfig cfg = { .budget = 500.0, .risk_limit = 50.0, .scale_step = 1.0, .max_dp_units = 100000 };
    PortfolioResult res;
    sp_portfolio_result_init(&res);

    ASSERT_EQ_INT(sp_knapsack_dp_solve(&list, &cfg, &res, NULL), SP_OK);
    ASSERT_NO_AUX_LEAK();
    ASSERT_EQ_INT(res.selection_count, 1);
    ASSERT_NEAR(res.total_expected_return, 250.0, 1e-9);
    ASSERT_TRUE(strcmp(res.selections[0].symbol, "HIGH") == 0);

    sp_portfolio_result_free(&res);
    sp_asset_list_free(&list);
}

static void test_dp_beats_greedy_and_matches_bruteforce(void) {
    /* Classic counterexample where Greedy fails: budget=10, A=(6,30), B=(5,22), C=(5,22) */
    AssetList list;
    sp_asset_list_init(&list);
    Asset a = make_asset(1, "A", 600, 300, 20);
    Asset b = make_asset(2, "B", 500, 220, 20);
    Asset c = make_asset(3, "C", 500, 220, 20);
    sp_asset_list_push(&list, &a);
    sp_asset_list_push(&list, &b);
    sp_asset_list_push(&list, &c);

    AlgoTracer tracer;
    ASSERT_TRUE(sp_tracer_init(&tracer, 1024));

    KnapsackDpConfig cfg = { .budget = 1000.0, .risk_limit = 50.0, .scale_step = 10.0, .max_dp_units = 100000 };
    PortfolioResult res;
    sp_portfolio_result_init(&res);

    ASSERT_EQ_INT(sp_knapsack_dp_solve(&list, &cfg, &res, &tracer), SP_OK);
    ASSERT_NO_AUX_LEAK();
    ASSERT_NEAR(res.total_expected_return, 440.0, 1e-9);
    ASSERT_EQ_INT(res.selection_count, 2);
    ASSERT_TRUE(tracer.count > 0);

    sp_tracer_free(&tracer);
    sp_portfolio_result_free(&res);
    sp_asset_list_free(&list);

    /* Random synthetic cross-verification against brute force (n=14) */
    AssetGenConfig gcfg = sp_default_asset_gen_config(14, 7777ULL);
    gcfg.min_price = 100.0;
    gcfg.max_price = 900.0;
    AssetList rand_list;
    sp_asset_list_init(&rand_list);
    ASSERT_EQ_INT(sp_generate_assets(&gcfg, &rand_list), SP_OK);

    double budget = 2500.0;
    double risk_lim = 75.0;
    double exact = brute_force_01(&rand_list, budget, risk_lim);

    KnapsackDpConfig rcfg = { .budget = budget, .risk_limit = risk_lim, .scale_step = 10.0, .max_dp_units = 100000 };
    PortfolioResult rres;
    sp_portfolio_result_init(&rres);
    ASSERT_EQ_INT(sp_knapsack_dp_solve(&rand_list, &rcfg, &rres, NULL), SP_OK);
    ASSERT_NO_AUX_LEAK();
    ASSERT_NEAR(rres.total_expected_return, exact, 1e-6);
    ASSERT_TRUE(rres.used_capital <= budget + 1e-6);

    sp_portfolio_result_free(&rres);
    sp_asset_list_free(&rand_list);
}

static void test_max_capacity_scaling(void) {
    AssetGenConfig gcfg = sp_default_asset_gen_config(40, 12345ULL);
    AssetList list;
    sp_asset_list_init(&list);
    ASSERT_EQ_INT(sp_generate_assets(&gcfg, &list), SP_OK);

    KnapsackDpConfig cfg = { .budget = 500000.0, .risk_limit = 100.0, .scale_step = 0.0, .max_dp_units = 5000 };
    PortfolioResult res;
    sp_portfolio_result_init(&res);

    ASSERT_EQ_INT(sp_knapsack_dp_solve(&list, &cfg, &res, NULL), SP_OK);
    ASSERT_NO_AUX_LEAK();
    ASSERT_TRUE(res.dp_capacity_units <= 5000);
    ASSERT_TRUE(res.used_capital <= 500000.0 + 1e-6);

    sp_portfolio_result_free(&res);
    sp_asset_list_free(&list);
}

int main(void) {
    printf("=== test_knapsack ===\n");
    RUN_TEST(test_insufficient_budget);
    RUN_TEST(test_single_asset);
    RUN_TEST(test_all_assets_selected);
    RUN_TEST(test_same_cost_and_zero_return);
    RUN_TEST(test_dp_beats_greedy_and_matches_bruteforce);
    RUN_TEST(test_max_capacity_scaling);
    TEST_SUMMARY("test_knapsack");
}
