#include "ui/app_state.h"
#include "algorithms/divide_conquer.h"
#include "algorithms/greedy_01.h"
#include "algorithms/kadane.h"
#include "data/csv_reader.h"
#include "data/generator.h"
#include "ui/views.h"
#include <stdio.h>
#include <string.h>

void sp_app_state_init(AppState *state) {
    memset(state, 0, sizeof(*state));
    sp_asset_list_init(&state->assets);
    sp_price_series_init(&state->prices, "THYAO");
    sp_benchmark_report_init(&state->last_benchmark);

    state->current_budget = 100000.0;
    state->current_risk_limit = 75.0;
    state->current_seed = 2026ULL;

    AssetGenConfig acfg = sp_default_asset_gen_config(100, state->current_seed);
    if (sp_generate_assets(&acfg, &state->assets) == SP_OK) {
        snprintf(state->asset_source_label, sizeof(state->asset_source_label),
                 "Sentetik (100 varlik, seed=2026)");
        /* Run real initial portfolio comparison (~0.2ms) so Dashboard opens with live data */
        if (sp_portfolio_compare_all(&state->assets, state->current_budget,
                                     state->current_risk_limit, 10.0, false,
                                     &state->last_portfolio_cmp) == SP_OK) {
            state->has_portfolio_cmp = true;
        }
    }

    PriceGenConfig pcfg = sp_default_price_gen_config(60, state->current_seed);
    if (sp_generate_price_series(&pcfg, &state->prices) == SP_OK) {
        snprintf(state->price_source_label, sizeof(state->price_source_label),
                 "Sentetik (THYAO, 60 gun)");
        if (sp_kadane_price_series(&state->prices, NULL, &state->last_kadane, NULL) == SP_OK &&
            sp_divide_conquer_price_series(&state->prices, NULL, &state->last_dc, NULL) == SP_OK) {
            state->has_subarray_cmp = true;
        }
    }
}

void sp_app_state_free(AppState *state) {
    if (!state) return;
    sp_asset_list_free(&state->assets);
    sp_price_series_free(&state->prices);
    sp_portfolio_comparison_free(&state->last_portfolio_cmp);
    sp_benchmark_report_free(&state->last_benchmark);
}

void sp_app_state_notify_data_changed(AppState *state) {
    if (!state) return;
    sp_dashboard_view_refresh(state);
    sp_portfolio_view_refresh(state);
    sp_profit_view_refresh(state);
    sp_sorting_view_refresh(state);
    sp_data_view_refresh(state);
}

void sp_app_state_notify_dashboard(AppState *state) {
    if (!state) return;
    sp_dashboard_view_refresh(state);
}

void sp_app_state_navigate(AppState *state, const char *page_name) {
    if (!state || !state->stack || !page_name) return;
    gtk_stack_set_visible_child_name(state->stack, page_name);
    if (state->nav_list) {
        static const char *kPages[] = {
            "dashboard", "portfolio", "profit", "sorting", "benchmark", "data", "guide"
        };
        for (int i = 0; i < 7; ++i) {
            if (strcmp(kPages[i], page_name) == 0) {
                GtkListBoxRow *row = gtk_list_box_get_row_at_index(state->nav_list, i);
                if (row) {
                    gtk_list_box_select_row(state->nav_list, row);
                }
                break;
            }
        }
    }
}
