#include "ui/views.h"
#include "ui/charts.h"
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    AppState  *state;
    GtkWidget *kpi_assets;
    GtkWidget *kpi_budget;
    GtkWidget *kpi_avg_risk;
    GtkWidget *kpi_max_ret;
    GtkWidget *kpi_bench;
    GtkWidget *chart_portfolio;
    GtkWidget *chart_bench;
    GtkWidget *status_info;
} DashboardCtx;

static void draw_dash_portfolio(GtkDrawingArea *a, cairo_t *cr, int w, int h, gpointer ud) {
    (void)a;
    DashboardCtx *ctx = (DashboardCtx *)ud;
    if (ctx->state->has_portfolio_cmp) {
        sp_chart_draw_portfolio_comparison(cr, w, h, &ctx->state->last_portfolio_cmp);
    } else {
        sp_chart_draw_portfolio_comparison(cr, w, h, NULL);
    }
}

static void draw_dash_bench(GtkDrawingArea *a, cairo_t *cr, int w, int h, gpointer ud) {
    (void)a;
    DashboardCtx *ctx = (DashboardCtx *)ud;
    if (ctx->state->has_benchmark) {
        sp_chart_draw_benchmark_metric(cr, w, h, &ctx->state->last_benchmark,
                                       BENCH_CAT_SORTING, BENCH_CHART_TIME,
                                       "Son Benchmark: Merge Sort vs Quick Sort (ms)");
    } else {
        sp_chart_draw_benchmark_metric(cr, w, h, NULL,
                                       BENCH_CAT_SORTING, BENCH_CHART_TIME,
                                       "Son Benchmark Ozeti");
    }
}

static GtkWidget *make_kpi_card(const char *label, GtkWidget **out_val_lbl, const char *val_css) {
    GtkWidget *card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_widget_add_css_class(card, "sp-card");
    gtk_widget_set_hexpand(card, TRUE);

    GtkWidget *l1 = gtk_label_new(label);
    gtk_label_set_xalign(GTK_LABEL(l1), 0.0f);
    gtk_widget_add_css_class(l1, "sp-kpi-label");
    gtk_box_append(GTK_BOX(card), l1);

    GtkWidget *l2 = gtk_label_new("-");
    gtk_label_set_xalign(GTK_LABEL(l2), 0.0f);
    gtk_widget_add_css_class(l2, val_css ? val_css : "sp-kpi-value");
    gtk_box_append(GTK_BOX(card), l2);

    *out_val_lbl = l2;
    return card;
}

static void on_quick_portfolio(GtkButton *b, gpointer ud) { (void)b; sp_app_state_navigate((AppState *)ud, "portfolio"); }
static void on_quick_profit(GtkButton *b, gpointer ud)    { (void)b; sp_app_state_navigate((AppState *)ud, "profit"); }
static void on_quick_sort(GtkButton *b, gpointer ud)      { (void)b; sp_app_state_navigate((AppState *)ud, "sorting"); }
static void on_quick_bench(GtkButton *b, gpointer ud)     { (void)b; sp_app_state_navigate((AppState *)ud, "benchmark"); }

GtkWidget *sp_dashboard_view_create(AppState *state) {
    DashboardCtx *ctx = (DashboardCtx *)calloc(1, sizeof(DashboardCtx));
    ctx->state = state;
    state->dashboard_ctx = ctx;

    GtkWidget *scroll = gtk_scrolled_window_new();
    GtkWidget *page = gtk_box_new(GTK_ORIENTATION_VERTICAL, 16);
    gtk_widget_add_css_class(page, "sp-page");
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroll), page);

    /* Title */
    GtkWidget *title = gtk_label_new("Dashboard — Finansal Algoritma Laboratuvari");
    gtk_label_set_xalign(GTK_LABEL(title), 0.0f);
    gtk_widget_add_css_class(title, "sp-page-title");
    gtk_box_append(GTK_BOX(page), title);

    GtkWidget *sub = gtk_label_new(
        "C17 + GTK4 + Cairo tabanli gercek zamanli algoritma karsilastirma ve performans analiz platformu.");
    gtk_label_set_xalign(GTK_LABEL(sub), 0.0f);
    gtk_widget_add_css_class(sub, "sp-page-subtitle");
    gtk_box_append(GTK_BOX(page), sub);

    /* 5 KPI Cards */
    GtkWidget *kpi_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_box_set_homogeneous(GTK_BOX(kpi_row), TRUE);
    gtk_box_append(GTK_BOX(kpi_row), make_kpi_card("TOPLAM VARLIK", &ctx->kpi_assets, "sp-kpi-value"));
    gtk_box_append(GTK_BOX(kpi_row), make_kpi_card("MEVCUT SERMAYE", &ctx->kpi_budget, "sp-kpi-accent"));
    gtk_box_append(GTK_BOX(kpi_row), make_kpi_card("ORTALAMA RISK SKORU", &ctx->kpi_avg_risk, "sp-kpi-value"));
    gtk_box_append(GTK_BOX(kpi_row), make_kpi_card("EN YUKSEK GETIRI", &ctx->kpi_max_ret, "sp-kpi-positive"));
    gtk_box_append(GTK_BOX(kpi_row), make_kpi_card("SON BENCHMARK", &ctx->kpi_bench, "sp-kpi-accent"));
    gtk_box_append(GTK_BOX(page), kpi_row);

    /* Quick Action Bar */
    GtkWidget *qa_card = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_widget_add_css_class(qa_card, "sp-card");
    GtkWidget *qa_lbl = gtk_label_new("Hizli Erisim:");
    gtk_widget_add_css_class(qa_lbl, "sp-section-title");
    gtk_box_append(GTK_BOX(qa_card), qa_lbl);

    GtkWidget *b1 = gtk_button_new_with_label("Portfoy Optimizasyonu");
    GtkWidget *b2 = gtk_button_new_with_label("Maksimum Kazanc");
    GtkWidget *b3 = gtk_button_new_with_label("Siralama (50K)");
    GtkWidget *b4 = gtk_button_new_with_label("Benchmark Laboratuvari");
    gtk_widget_add_css_class(b1, "sp-btn-primary");
    gtk_widget_add_css_class(b2, "sp-btn-secondary");
    gtk_widget_add_css_class(b3, "sp-btn-secondary");
    gtk_widget_add_css_class(b4, "sp-btn-success");
    g_signal_connect(b1, "clicked", G_CALLBACK(on_quick_portfolio), state);
    g_signal_connect(b2, "clicked", G_CALLBACK(on_quick_profit), state);
    g_signal_connect(b3, "clicked", G_CALLBACK(on_quick_sort), state);
    g_signal_connect(b4, "clicked", G_CALLBACK(on_quick_bench), state);
    gtk_box_append(GTK_BOX(qa_card), b1);
    gtk_box_append(GTK_BOX(qa_card), b2);
    gtk_box_append(GTK_BOX(qa_card), b3);
    gtk_box_append(GTK_BOX(qa_card), b4);
    gtk_box_append(GTK_BOX(page), qa_card);

    /* Dual Cairo Chart Row */
    GtkWidget *charts_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 14);
    gtk_box_set_homogeneous(GTK_BOX(charts_row), TRUE);

    GtkWidget *c1_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_add_css_class(c1_box, "sp-card");
    ctx->chart_portfolio = gtk_drawing_area_new();
    gtk_widget_set_size_request(ctx->chart_portfolio, -1, 290);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(ctx->chart_portfolio), draw_dash_portfolio, ctx, NULL);
    gtk_box_append(GTK_BOX(c1_box), ctx->chart_portfolio);
    gtk_box_append(GTK_BOX(charts_row), c1_box);

    GtkWidget *c2_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_add_css_class(c2_box, "sp-card");
    ctx->chart_bench = gtk_drawing_area_new();
    gtk_widget_set_size_request(ctx->chart_bench, -1, 290);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(ctx->chart_bench), draw_dash_bench, ctx, NULL);
    gtk_box_append(GTK_BOX(c2_box), ctx->chart_bench);
    gtk_box_append(GTK_BOX(charts_row), c2_box);

    gtk_box_append(GTK_BOX(page), charts_row);

    /* Active Dataset Status Card */
    GtkWidget *info_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_widget_add_css_class(info_card, "sp-card");
    GtkWidget *it = gtk_label_new("Aktif Veri ve Sistem Ozeti");
    gtk_label_set_xalign(GTK_LABEL(it), 0.0f);
    gtk_widget_add_css_class(it, "sp-section-title");
    gtk_box_append(GTK_BOX(info_card), it);

    ctx->status_info = gtk_label_new("");
    gtk_label_set_xalign(GTK_LABEL(ctx->status_info), 0.0f);
    gtk_label_set_wrap(GTK_LABEL(ctx->status_info), TRUE);
    gtk_widget_add_css_class(ctx->status_info, "sp-muted");
    gtk_box_append(GTK_BOX(info_card), ctx->status_info);
    gtk_box_append(GTK_BOX(page), info_card);

    sp_dashboard_view_refresh(state);
    return scroll;
}

void sp_dashboard_view_refresh(AppState *state) {
    if (!state || !state->dashboard_ctx) return;
    DashboardCtx *ctx = (DashboardCtx *)state->dashboard_ctx;

    char buf[128];
    snprintf(buf, sizeof(buf), "%zu", state->assets.count);
    gtk_label_set_text(GTK_LABEL(ctx->kpi_assets), buf);

    snprintf(buf, sizeof(buf), "%.0f TL", state->current_budget);
    gtk_label_set_text(GTK_LABEL(ctx->kpi_budget), buf);

    double risk_sum = 0.0;
    double max_ret = 0.0;
    for (size_t i = 0; i < state->assets.count; ++i) {
        risk_sum += state->assets.items[i].risk_score;
        if (state->assets.items[i].expected_return > max_ret) {
            max_ret = state->assets.items[i].expected_return;
        }
    }
    double avg_risk = (state->assets.count > 0) ? (risk_sum / (double)state->assets.count) : 0.0;
    snprintf(buf, sizeof(buf), "%.1f / 100", avg_risk);
    gtk_label_set_text(GTK_LABEL(ctx->kpi_avg_risk), buf);

    snprintf(buf, sizeof(buf), "+%.0f TL", max_ret);
    gtk_label_set_text(GTK_LABEL(ctx->kpi_max_ret), buf);

    if (state->has_benchmark) {
        snprintf(buf, sizeof(buf), "%zu olcum", state->last_benchmark.count);
    } else if (state->has_portfolio_cmp) {
        snprintf(buf, sizeof(buf), "Acik %%%.2f", state->last_portfolio_cmp.optimality_gap_pct);
    } else {
        snprintf(buf, sizeof(buf), "Hazir");
    }
    gtk_label_set_text(GTK_LABEL(ctx->kpi_bench), buf);

    char info[512];
    snprintf(info, sizeof(info),
             "Varlik Kaynagi: %s  |  Fiyat Serisi: %s (%zu gun)\n"
             "Aktif Risk Limiti: <= %.1f  |  Seed: %llu  |  Not: Uygulama yalnizca akademik ve deneysel amaclidir.",
             state->asset_source_label, state->price_source_label, state->prices.count,
             state->current_risk_limit, (unsigned long long)state->current_seed);
    gtk_label_set_text(GTK_LABEL(ctx->status_info), info);

    gtk_widget_queue_draw(ctx->chart_portfolio);
    gtk_widget_queue_draw(ctx->chart_bench);
}
