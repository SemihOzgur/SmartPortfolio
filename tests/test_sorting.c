#include "test_common.h"
#include "algorithms/merge_sort.h"
#include "algorithms/quick_sort.h"
#include "data/generator.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void test_empty_and_single(void) {
    SortResult mr, qr;
    ASSERT_EQ_INT(sp_merge_sort_assets(NULL, 0, SORT_KEY_PRICE, SORT_ASC, &mr, NULL), SP_OK);
    ASSERT_EQ_INT(sp_quick_sort_assets(NULL, 0, SORT_KEY_PRICE, SORT_ASC, QUICKSORT_PIVOT_MEDIAN3, 1, &qr, NULL), SP_OK);
    ASSERT_TRUE(mr.verified_sorted && qr.verified_sorted);
}

static void test_ascending_descending_duplicates_and_stability(void) {
    /* Duplicate prices with distinct IDs to verify Merge Sort stability */
    Asset orig[8];
    double vals[8] = { 50.0, 20.0, 50.0, 10.0, 20.0, 50.0, 10.0, 30.0 };
    for (int i = 0; i < 8; ++i) {
        memset(&orig[i], 0, sizeof(Asset));
        orig[i].id = (uint32_t)(i + 1);
        snprintf(orig[i].symbol, sizeof(orig[i].symbol), "S%d", i + 1);
        orig[i].price = vals[i];
        orig[i].volume = (double)(1000 - i * 10);
        orig[i].risk_score = 20.0;
        orig[i].expected_return = 10.0;
    }

    Asset m_arr[8], q_arr[8];
    memcpy(m_arr, orig, sizeof(orig));
    memcpy(q_arr, orig, sizeof(orig));

    SortResult mr, qr;
    ASSERT_EQ_INT(sp_merge_sort_assets(m_arr, 8, SORT_KEY_PRICE, SORT_ASC, &mr, NULL), SP_OK);
    ASSERT_NO_AUX_LEAK();
    ASSERT_TRUE(mr.verified_sorted);

    /* Verify stability: among price==50.0 items, original IDs 1, 3, 6 must remain strictly increasing */
    uint32_t last_id_50 = 0;
    for (int i = 0; i < 8; ++i) {
        if (fabs(m_arr[i].price - 50.0) < 1e-9) {
            ASSERT_TRUE(m_arr[i].id > last_id_50);
            last_id_50 = m_arr[i].id;
        }
    }

    ASSERT_EQ_INT(sp_quick_sort_assets(q_arr, 8, SORT_KEY_PRICE, SORT_ASC, QUICKSORT_PIVOT_MEDIAN3, 42, &qr, NULL), SP_OK);
    ASSERT_NO_AUX_LEAK();
    ASSERT_TRUE(qr.verified_sorted);
    ASSERT_EQ_INT(qr.metrics.aux_peak_bytes, 0);

    /* Already sorted (ascending) & reverse sorted (descending) */
    ASSERT_EQ_INT(sp_quick_sort_assets(q_arr, 8, SORT_KEY_PRICE, SORT_ASC, QUICKSORT_PIVOT_RANDOM, 42, &qr, NULL), SP_OK);
    ASSERT_TRUE(qr.verified_sorted);
    ASSERT_EQ_INT(sp_quick_sort_assets(q_arr, 8, SORT_KEY_PRICE, SORT_DESC, QUICKSORT_PIVOT_MEDIAN3, 42, &qr, NULL), SP_OK);
    ASSERT_TRUE(qr.verified_sorted);
}

static void test_large_50k_random_and_sorted(void) {
    const size_t n = 50000;
    AssetGenConfig cfg = sp_default_asset_gen_config(n, 2026ULL);
    AssetList base;
    sp_asset_list_init(&base);
    ASSERT_EQ_INT(sp_generate_assets(&cfg, &base), SP_OK);

    AssetList copy_m, copy_q;
    ASSERT_TRUE(sp_asset_list_clone(&base, &copy_m));
    ASSERT_TRUE(sp_asset_list_clone(&base, &copy_q));

    SortResult mr, qr;
    ASSERT_EQ_INT(sp_merge_sort_assets(copy_m.items, n, SORT_KEY_VOLUME, SORT_DESC, &mr, NULL), SP_OK);
    ASSERT_NO_AUX_LEAK();
    ASSERT_TRUE(mr.verified_sorted);
    ASSERT_TRUE(mr.metrics.aux_peak_bytes == n * sizeof(Asset));

    ASSERT_EQ_INT(sp_quick_sort_assets(copy_q.items, n, SORT_KEY_VOLUME, SORT_DESC,
                                       QUICKSORT_PIVOT_MEDIAN3, 2026ULL, &qr, NULL), SP_OK);
    ASSERT_NO_AUX_LEAK();
    ASSERT_TRUE(qr.verified_sorted);
    ASSERT_EQ_INT(qr.metrics.aux_peak_bytes, 0);

    /* Verify exact same sorted key sequence for both algorithms */
    for (size_t i = 0; i < n; ++i) {
        ASSERT_NEAR(copy_m.items[i].volume, copy_q.items[i].volume, 1e-9);
    }

    sp_asset_list_free(&copy_m);
    sp_asset_list_free(&copy_q);
    sp_asset_list_free(&base);
}

int main(void) {
    printf("=== test_sorting ===\n");
    RUN_TEST(test_empty_and_single);
    RUN_TEST(test_ascending_descending_duplicates_and_stability);
    RUN_TEST(test_large_50k_random_and_sorted);
    TEST_SUMMARY("test_sorting");
}
