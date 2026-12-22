#include "test_common.h"
#include "algorithms/divide_conquer.h"
#include "algorithms/kadane.h"
#include "data/generator.h"
#include <stdio.h>
#include <stdlib.h>

static void test_negative_and_single(void) {
    double neg[] = { -12.0, -4.0, -9.0, -2.5, -7.0 };
    SubarrayResult k_res, dc_res;
    ASSERT_EQ_INT(sp_kadane_diffs(neg, 5, &k_res, NULL), SP_OK);
    ASSERT_EQ_INT(sp_divide_conquer_diffs(neg, 5, &dc_res, NULL), SP_OK);
    ASSERT_NO_AUX_LEAK();
    ASSERT_NEAR(dc_res.max_diff_sum, -2.5, 1e-9);
    ASSERT_NEAR(dc_res.max_diff_sum, k_res.max_diff_sum, 1e-9);

    double single[] = { -1.0 };
    ASSERT_EQ_INT(sp_divide_conquer_diffs(single, 1, &dc_res, NULL), SP_OK);
    ASSERT_NEAR(dc_res.max_diff_sum, -1.0, 1e-9);
}

static void test_matches_kadane_across_large_datasets(void) {
    size_t test_sizes[] = { 10, 100, 1000, 15000 };
    for (size_t s = 0; s < 4; ++s) {
        PriceGenConfig cfg = sp_default_price_gen_config(test_sizes[s], 9000ULL + s);
        PriceSeries series;
        sp_price_series_init(&series, "TEST");
        ASSERT_EQ_INT(sp_generate_price_series(&cfg, &series), SP_OK);

        SubarrayResult k_res, dc_res;
        ASSERT_EQ_INT(sp_kadane_price_series(&series, NULL, &k_res, NULL), SP_OK);
        ASSERT_EQ_INT(sp_divide_conquer_price_series(&series, NULL, &dc_res, NULL), SP_OK);
        ASSERT_NO_AUX_LEAK();
        ASSERT_NEAR(k_res.gross_profit, dc_res.gross_profit, 1e-6);
        ASSERT_NEAR(k_res.max_diff_sum, dc_res.max_diff_sum, 1e-6);

        sp_price_series_free(&series);
    }
}

int main(void) {
    printf("=== test_divide_conquer ===\n");
    RUN_TEST(test_negative_and_single);
    RUN_TEST(test_matches_kadane_across_large_datasets);
    TEST_SUMMARY("test_divide_conquer");
}
