#include "ui/views.h"
#include "ui/charts.h"
#include "ui/responsive.h"
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    AppState  *state;
    GtkWidget *kpi_assets;
    GtkWidget *kpi_assets_hint;
    GtkWidget *kpi_budget;
    GtkWidget *kpi_budget_hint;
    GtkWidget *kpi_avg_risk;
    GtkWidget *kpi_risk_hint;
    GtkWidget *kpi_max_ret;
    GtkWidget *kpi_ret_hint;
    GtkWidget *chart_portfolio;
    GtkWidget *chart_second;
    GtkWidget *status_info;
} DashboardCtx;

static void draw_dash_portfolio(GtkDrawingArea *a, cairo_t *cr, int w, int h, gpointer ud) {
    (void)a;
    DashboardCtx *ctx = (DashboardCtx *)ud;
    sp_chart_draw_portfolio_comparison(cr, w, h,
        ctx->state->has_portfolio_cmp ? &ctx->state->last_portfolio_cmp : NULL);
}

static void draw_dash_second(GtkDrawingArea *a, cairo_t *cr, int w, int h, gpointer ud) {
    (void)a;
    DashboardCtx *ctx = (DashboardCtx *)ud;
    if (ctx->state->has_benchmark) {
        sp_chart_draw_benchmark_metric(cr, w, h, &ctx->state->last_benchmark,
                                       BENCH_CAT_SORTING, BENCH_CHART_TIME,
                                       "Benchmark: Merge Sort vs Quick Sort (ms)");
    } else {
        sp_chart_draw_price_and_window(cr, w, h, &ctx->state->prices,
            ctx->state->has_subarray_cmp ? &ctx->state->last_kadane : NULL, -1);
    }
}

static void on_quick_portfolio(GtkButton *b, gpointer ud) { (void)b; sp_app_state_navigate((AppState *)ud, "portfolio"); }
static void on_quick_profit(GtkButton *b, gpointer ud)    { (void)b; sp_app_state_navigate((AppState *)ud, "profit"); }
static void on_quick_sort(GtkButton *b, gpointer ud)      { (void)b; sp_app_state_navigate((AppState *)ud, "sorting"); }
static void on_quick_bench(GtkButton *b, gpointer ud)     { (void)b; sp_app_state_navigate((AppState *)ud, "benchmark"); }

GtkWidget *sp_dashboard_view_create(AppState *state) {
    DashboardCtx *ctx = (DashboardCtx *)calloc(1, sizeof(DashboardCtx));
    ctx->state = state;
    state->dashboard_ctx = ctx;

    GtkWidget *page = NULL;
    GtkWidget *scroll = sp_ui_page_scroll_new(&page);

    GtkWidget *btn_bench = gtk_button_new_with_label("Benchmark Baslat ->");
    gtk_widget_add_css_class(btn_bench, "sp-btn-primary");
    g_signal_connect(btn_bench, "clicked", G_CALLBACK(on_quick_bench), state);

    gtk_box_append(GTK_BOX(page), sp_ui_page_header_new(
        "Genel Bakis",
        "SmartPortfolio C17 + GTK4 algoritma karsilastirma ve performans laboratuvari.",
        NULL, btn_bench));

    /* 4 Clean KPI Cards */
    GtkWidget *kpi_flow = sp_ui_flow_new(1, 4, 12, TRUE);
    sp_ui_flow_append(kpi_flow, sp_ui_kpi_card_new("TOPLAM VARLIK", "-", "sp-kpi-value", &ctx->kpi_assets, &ctx->kpi_assets_hint));
    sp_ui_flow_append(kpi_flow, sp_ui_kpi_card_new("MEVCUT SERMAYE", "-", "sp-kpi-accent", &ctx->kpi_budget, &ctx->kpi_budget_hint));
    sp_ui_flow_append(kpi_flow, sp_ui_kpi_card_new("ORTALAMA RISK", "-", "sp-kpi-amber", &ctx->kpi_avg_risk, &ctx->kpi_risk_hint));
    sp_ui_flow_append(kpi_flow, sp_ui_kpi_card_new("OPTIMAL DP GETIRI", "-", "sp-kpi-positive", &ctx->kpi_max_ret, &ctx->kpi_ret_hint));
    gtk_box_append(GTK_BOX(page), kpi_flow);

    /* Dual Live Cairo Charts */
    GtkWidget *charts_flow = sp_ui_flow_new(1, 2, 14, TRUE);

    GtkWidget *c1_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_add_css_class(c1_box, "sp-card");
    ctx->chart_portfolio = gtk_drawing_area_new();
    gtk_widget_set_hexpand(ctx->chart_portfolio, TRUE);
    gtk_widget_set_size_request(ctx->chart_portfolio, 240, 290);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(ctx->chart_portfolio), draw_dash_portfolio, ctx, NULL);
    gtk_box_append(GTK_BOX(c1_box), ctx->chart_portfolio);
    sp_ui_flow_append(charts_flow, c1_box);

    GtkWidget *c2_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_add_css_class(c2_box, "sp-card");
    ctx->chart_second = gtk_drawing_area_new();
    gtk_widget_set_hexpand(ctx->chart_second, TRUE);
    gtk_widget_set_size_request(ctx->chart_second, 240, 290);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(ctx->chart_second), draw_dash_second, ctx, NULL);
    gtk_box_append(GTK_BOX(c2_box), ctx->chart_second);
    sp_ui_flow_append(charts_flow, c2_box);
    gtk_box_append(GTK_BOX(page), charts_flow);

    /* Clean Quick Navigation + Status Footer */
    GtkWidget *bottom = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_add_css_class(bottom, "sp-card-soft");

    GtkWidget *qa = sp_ui_flow_new(1, 3, 10, FALSE);
    GtkWidget *b1 = gtk_button_new_with_label("Portfoy Optimizasyonu");
    GtkWidget *b2 = gtk_button_new_with_label("Maksimum Kazanc");
    GtkWidget *b3 = gtk_button_new_with_label("Siralama (50.000 Kayit)");
    gtk_widget_add_css_class(b1, "sp-btn-secondary");
    gtk_widget_add_css_class(b2, "sp-btn-secondary");
    gtk_widget_add_css_class(b3, "sp-btn-secondary");
    g_signal_connect(b1, "clicked", G_CALLBACK(on_quick_portfolio), state);
    g_signal_connect(b2, "clicked", G_CALLBACK(on_quick_profit), state);
    g_signal_connect(b3, "clicked", G_CALLBACK(on_quick_sort), state);
    sp_ui_flow_append(qa, b1);
    sp_ui_flow_append(qa, b2);
    sp_ui_flow_append(qa, b3);
    gtk_box_append(GTK_BOX(bottom), qa);

    ctx->status_info = sp_ui_wrap_label_new("", "sp-muted");
    gtk_box_append(GTK_BOX(bottom), ctx->status_info);
    gtk_box_append(GTK_BOX(page), bottom);

    sp_dashboard_view_refresh(state);
    return scroll;
}

void sp_dashboard_view_refresh(AppState *state) {
    if (!state || !state->dashboard_ctx) return;
    DashboardCtx *ctx = (DashboardCtx *)state->dashboard_ctx;

    char buf[128], hint[128];
    snprintf(buf, sizeof(buf), "%zu", state->assets.count);
    snprintf(hint, sizeof(hint), "%s", state->asset_source_label);
    gtk_label_set_text(GTK_LABEL(ctx->kpi_assets), buf);
    gtk_label_set_text(GTK_LABEL(ctx->kpi_assets_hint), hint);

    snprintf(buf, sizeof(buf), "%.0f TL", state->current_budget);
    snprintf(hint, sizeof(hint), "Risk Limiti <= %.0f", state->current_risk_limit);
    gtk_label_set_text(GTK_LABEL(ctx->kpi_budget), buf);
    gtk_label_set_text(GTK_LABEL(ctx->kpi_budget_hint), hint);

    double risk_sum = 0.0;
    for (size_t i = 0; i < state->assets.count; ++i) {
        risk_sum += state->assets.items[i].risk_score;
    }
    double avg_risk = (state->assets.count > 0) ? (risk_sum / (double)state->assets.count) : 0.0;
    snprintf(buf, sizeof(buf), "%.1f / 100", avg_risk);
    snprintf(hint, sizeof(hint), "Seed: %llu", (unsigned long long)state->current_seed);
    gtk_label_set_text(GTK_LABEL(ctx->kpi_avg_risk), buf);
    gtk_label_set_text(GTK_LABEL(ctx->kpi_risk_hint), hint);

    if (state->has_portfolio_cmp) {
        snprintf(buf, sizeof(buf), "+%.0f TL", state->last_portfolio_cmp.dp_01.total_expected_return);
        snprintf(hint, sizeof(hint), "0/1 Greedy Acigi: %%%.2f", state->last_portfolio_cmp.optimality_gap_pct);
    } else {
        snprintf(buf, sizeof(buf), "Hazir");
        snprintf(hint, sizeof(hint), "Hesaplama bekleniyor");
    }
    gtk_label_set_text(GTK_LABEL(ctx->kpi_max_ret), buf);
    gtk_label_set_text(GTK_LABEL(ctx->kpi_ret_hint), hint);

    char info[384];
    snprintf(info, sizeof(info),
             "Fiyat Serisi: %s (%zu gun)  |  %s  |  Akademik amacli deneysel analiz platformudur.",
             state->price_source_label, state->prices.count,
             state->has_benchmark ? "Benchmark olcumleri hazir" : "Benchmark icin 'Benchmark Baslat' butonunu kullanin");
    gtk_label_set_text(GTK_LABEL(ctx->status_info), info);

    gtk_widget_queue_draw(ctx->chart_portfolio);
    gtk_widget_queue_draw(ctx->chart_second);
}
