#include "test_common.h"
#include "benchmark/benchmark.h"
#include "data/csv_reader.h"
#include "data/exporter.h"
#include "data/generator.h"
#include <stdio.h>
#include <string.h>

static void test_seed_reproducibility(void) {
    AssetGenConfig cfg = sp_default_asset_gen_config(250, 1337ULL);
    AssetList a, b;
    sp_asset_list_init(&a);
    sp_asset_list_init(&b);
    ASSERT_EQ_INT(sp_generate_assets(&cfg, &a), SP_OK);
    ASSERT_EQ_INT(sp_generate_assets(&cfg, &b), SP_OK);
    ASSERT_EQ_INT(a.count, b.count);
    for (size_t i = 0; i < a.count; ++i) {
        ASSERT_TRUE(strcmp(a.items[i].symbol, b.items[i].symbol) == 0);
        ASSERT_NEAR(a.items[i].price, b.items[i].price, 1e-12);
        ASSERT_NEAR(a.items[i].expected_return, b.items[i].expected_return, 1e-12);
        ASSERT_NEAR(a.items[i].risk_score, b.items[i].risk_score, 1e-12);
    }
    sp_asset_list_free(&a);
    sp_asset_list_free(&b);
}

static void test_csv_import_sample_files(void) {
    char asset_path[512];
    char price_path[512];
    snprintf(asset_path, sizeof(asset_path), "%s/data/sample_assets.csv", SP_SOURCE_DIR);
    snprintf(price_path, sizeof(price_path), "%s/data/sample_prices.csv", SP_SOURCE_DIR);

    AssetList assets;
    sp_asset_list_init(&assets);
    CsvImportReport rep;
    ASSERT_EQ_INT(sp_csv_load_assets(asset_path, &assets, &rep), SP_OK);
    ASSERT_TRUE(assets.count >= 15);
    ASSERT_EQ_INT(rep.rows_skipped, 0);

    PriceSeries series;
    sp_price_series_init(&series, "THYAO");
    ASSERT_EQ_INT(sp_csv_load_price_series(price_path, NULL, &series, &rep), SP_OK);
    ASSERT_TRUE(series.count >= 20);

    sp_asset_list_free(&assets);
    sp_price_series_free(&series);
}

static void test_benchmark_suite_and_export(void) {
    const size_t sizes[] = { 100, 500 };
    BenchmarkConfig cfg = {
        .sizes = sizes,
        .size_count = 2,
        .seed = 42ULL,
        .warmup_runs = 1,
        .measure_runs = 5,
        .portfolio_budget = 100000.0,
        .portfolio_risk_limit = 70.0,
        .sort_key = SORT_KEY_VOLUME,
        .run_portfolio = true,
        .run_subarray = true,
        .run_sorting = true
    };
    BenchmarkReport report;
    sp_benchmark_report_init(&report);

    ASSERT_EQ_INT(sp_benchmark_run(&cfg, &report, NULL, NULL), SP_OK);
    ASSERT_EQ_INT(report.count, 16); /* 2 sizes * (4 + 2 + 2) */
    for (size_t i = 0; i < report.count; ++i) {
        ASSERT_TRUE(report.rows[i].verified);
        ASSERT_TRUE(report.rows[i].avg_ms >= 0.0);
        ASSERT_TRUE(report.rows[i].min_ms <= report.rows[i].avg_ms + 1e-6);
        ASSERT_TRUE(report.rows[i].avg_ms <= report.rows[i].max_ms + 1e-6);
    }

    const char *csv_out = "/tmp/smartportfolio_test_bench.csv";
    ASSERT_EQ_INT(sp_export_benchmark_csv(&report, csv_out), SP_OK);

#ifdef SP_HAVE_CAIRO
    const char *pdf_out = "/tmp/smartportfolio_test_bench.pdf";
    ASSERT_EQ_INT(sp_export_benchmark_pdf(&report, pdf_out), SP_OK);
#endif

    sp_benchmark_report_free(&report);
}

int main(void) {
    printf("=== test_data_benchmark ===\n");
    RUN_TEST(test_seed_reproducibility);
    RUN_TEST(test_csv_import_sample_files);
    RUN_TEST(test_benchmark_suite_and_export);
    TEST_SUMMARY("test_data_benchmark");
}
