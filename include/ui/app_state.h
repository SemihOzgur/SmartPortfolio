#ifndef SMARTPORTFOLIO_UI_APP_STATE_H
#define SMARTPORTFOLIO_UI_APP_STATE_H

#include "benchmark/benchmark.h"
#include "models/asset.h"
#include "models/portfolio_result.h"
#include "models/price_data.h"
#include "models/sort_result.h"
#include "models/subarray_result.h"
#include <gtk/gtk.h>

typedef struct {
    GtkWindow      *window;
    GtkStack       *stack;
    GtkListBox     *nav_list;

    /* Shared active datasets */
    AssetList       assets;
    PriceSeries     prices;
    double          current_budget;
    double          current_risk_limit;
    uint64_t        current_seed;
    char            asset_source_label[128];
    char            price_source_label[128];

    /* Latest cached results for Dashboard & Presentation */
    PortfolioComparison last_portfolio_cmp;
    bool                has_portfolio_cmp;
    SubarrayResult      last_kadane;
    SubarrayResult      last_dc;
    bool                has_subarray_cmp;
    SortResult          last_merge_sort;
    SortResult          last_quick_sort;
    bool                has_sort_cmp;
    BenchmarkReport     last_benchmark;
    bool                has_benchmark;

    /* Refresh hooks called when active data or benchmark updates */
    void (*on_data_changed)(void *app_state);
    void (*on_dashboard_refresh)(void *app_state);

    /* View private pointers */
    void *dashboard_ctx;
    void *portfolio_ctx;
    void *profit_ctx;
    void *sorting_ctx;
    void *benchmark_ctx;
    void *data_ctx;
    void *guide_ctx;

    /* Optional notebook references for deterministic UI presentation / capture */
    GtkWidget *portfolio_notebook;
    GtkWidget *profit_notebook;
    GtkWidget *sorting_notebook;
    GtkWidget *benchmark_notebook;
} AppState;

void sp_app_state_init(AppState *state);
void sp_app_state_free(AppState *state);
void sp_app_state_notify_data_changed(AppState *state);
void sp_app_state_notify_dashboard(AppState *state);
void sp_app_state_navigate(AppState *state, const char *page_name);

#endif /* SMARTPORTFOLIO_UI_APP_STATE_H */
