#include "test_common.h"
#include "algorithms/kadane.h"
#include "core/algo_trace.h"
#include <stdio.h>

static void test_all_positive(void) {
    double diffs[] = { 3.0, 5.0, 2.0, 8.0 };
    SubarrayResult res;
    ASSERT_EQ_INT(sp_kadane_diffs(diffs, 4, &res, NULL), SP_OK);
    ASSERT_NO_AUX_LEAK();
    ASSERT_EQ_INT(res.diff_start, 0);
    ASSERT_EQ_INT(res.diff_end, 3);
    ASSERT_NEAR(res.max_diff_sum, 18.0, 1e-9);
    ASSERT_EQ_INT(res.metrics.aux_peak_bytes, 0);
}

static void test_all_negative(void) {
    double diffs[] = { -8.0, -3.0, -10.0, -5.0 };
    SubarrayResult res;
    ASSERT_EQ_INT(sp_kadane_diffs(diffs, 4, &res, NULL), SP_OK);
    ASSERT_NO_AUX_LEAK();
    ASSERT_EQ_INT(res.diff_start, 1);
    ASSERT_EQ_INT(res.diff_end, 1);
    ASSERT_NEAR(res.max_diff_sum, -3.0, 1e-9);
    ASSERT_TRUE(!res.is_profitable);
}

static void test_prompt_example_prices(void) {
    /* Prices: 100, 105, 98, 110, 120, 115, 130, 125 => Best: buy day 2 (98) -> sell day 6 (130), profit=32 */
    double prices[] = { 100, 105, 98, 110, 120, 115, 130, 125 };
    PriceSeries series;
    sp_price_series_init(&series, "EX");
    for (size_t i = 0; i < 8; ++i) {
        char d[16];
        snprintf(d, sizeof(d), "2026-01-%02zu", i + 1);
        sp_price_series_push(&series, d, prices[i]);
    }

    AlgoTracer tracer;
    ASSERT_TRUE(sp_tracer_init(&tracer, 256));

    SubarrayResult res;
    ASSERT_EQ_INT(sp_kadane_price_series(&series, NULL, &res, &tracer), SP_OK);
    ASSERT_EQ_INT(res.buy_day, 2);
    ASSERT_EQ_INT(res.sell_day, 6);
    ASSERT_NEAR(res.gross_profit, 32.0, 1e-9);
    ASSERT_EQ_INT(tracer.count, 7);

    /* With fixed commission of 2.0 TL */
    CommissionConfig comm = { .fixed_fee = 2.0, .percent_rate = 0.0 };
    ASSERT_EQ_INT(sp_kadane_price_series(&series, &comm, &res, NULL), SP_OK);
    ASSERT_NEAR(res.net_profit, 30.0, 1e-9);

    sp_tracer_free(&tracer);
    sp_price_series_free(&series);
}

static void test_single_and_empty(void) {
    double single[] = { 42.5 };
    SubarrayResult res;
    ASSERT_EQ_INT(sp_kadane_diffs(single, 1, &res, NULL), SP_OK);
    ASSERT_NEAR(res.max_diff_sum, 42.5, 1e-9);
    ASSERT_EQ_INT(res.buy_day, 0);
    ASSERT_EQ_INT(res.sell_day, 1);

    ASSERT_EQ_INT(sp_kadane_diffs(NULL, 0, &res, NULL), SP_ERR_EMPTY);
}

int main(void) {
    printf("=== test_kadane ===\n");
    RUN_TEST(test_all_positive);
    RUN_TEST(test_all_negative);
    RUN_TEST(test_prompt_example_prices);
    RUN_TEST(test_single_and_empty);
    TEST_SUMMARY("test_kadane");
}
