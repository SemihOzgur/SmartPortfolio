#include "ui/views.h"
#include "algorithms/algo_catalog.h"
#include "algorithms/divide_conquer.h"
#include "algorithms/kadane.h"
#include "core/algo_trace.h"
#include "ui/charts.h"
#include "ui/explain_dialog.h"
#include "ui/responsive.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    AppState      *state;
    GtkWidget     *spin_fixed_fee;
    GtkWidget     *spin_pct_fee;
    GtkWidget     *lbl_series_info;

    /* 4 Clean KPI Cards */
    GtkWidget     *kpi_profit;
    GtkWidget     *kpi_profit_hint;
    GtkWidget     *kpi_buy;
    GtkWidget     *kpi_buy_hint;
    GtkWidget     *kpi_sell;
    GtkWidget     *kpi_sell_hint;
    GtkWidget     *kpi_speed;
    GtkWidget     *kpi_speed_hint;

    GtkWidget     *draw_price;
    GtkWidget     *draw_trace;
    GtkWidget     *grid_cmp;
    GtkWidget     *lbl_cmp_verify;
    GtkWidget     *lbl_explanation;
    GtkWidget     *lbl_step_info;
    GtkWidget     *btn_play;

    SubarrayResult res_kadane;
    SubarrayResult res_dc;
    AlgoTracer     tracer_kadane;
    AlgoTracer     tracer_dc;
    bool           viewing_dc;
    size_t         step_idx;
    guint          anim_timer;
} ProfitCtx;

static AlgoTracer *active_tracer(ProfitCtx *ctx) {
    return ctx->viewing_dc ? &ctx->tracer_dc : &ctx->tracer_kadane;
}

static void draw_price_cb(GtkDrawingArea *a, cairo_t *cr, int w, int h, gpointer ud) {
    (void)a;
    ProfitCtx *ctx = (ProfitCtx *)ud;
    const SubarrayResult *r = ctx->res_kadane.valid ? &ctx->res_kadane : NULL;
    int hl_day = -1;
    AlgoTracer *tr = active_tracer(ctx);
    if (tr->count > 0 && ctx->step_idx < tr->count) {
        hl_day = (int)tr->steps[ctx->step_idx].a + 1;
    }
    sp_chart_draw_price_and_window(cr, w, h, &ctx->state->prices, r, hl_day);
}

static void draw_profit_trace_cb(GtkDrawingArea *a, cairo_t *cr, int w, int h, gpointer ud) {
    (void)a;
    ProfitCtx *ctx = (ProfitCtx *)ud;
    AlgoTracer *tr = active_tracer(ctx);
    sp_chart_draw_trace_step(cr, w, h, tr, ctx->step_idx,
                             ctx->viewing_dc ? "Divide & Conquer Bolme/Birlestirme Izi"
                                             : "Kadane Tek Gecis Tarama Izi");
}

static void update_profit_step_ui(ProfitCtx *ctx) {
    AlgoTracer *tr = active_tracer(ctx);
    char buf[64];
    if (tr->count > 0) {
        snprintf(buf, sizeof(buf), "Adim %zu / %zu", ctx->step_idx + 1, tr->count);
    } else {
        snprintf(buf, sizeof(buf), "Adim 0 / 0");
    }
    gtk_label_set_text(GTK_LABEL(ctx->lbl_step_info), buf);
    gtk_widget_queue_draw(ctx->draw_trace);
    gtk_widget_queue_draw(ctx->draw_price);
}

static gboolean on_profit_tick(gpointer ud) {
    ProfitCtx *ctx = (ProfitCtx *)ud;
    AlgoTracer *tr = active_tracer(ctx);
    if (tr->count == 0 || ctx->step_idx + 1 >= tr->count) {
        ctx->anim_timer = 0;
        gtk_button_set_label(GTK_BUTTON(ctx->btn_play), "Oynat");
        return G_SOURCE_REMOVE;
    }
    ctx->step_idx++;
    update_profit_step_ui(ctx);
    return G_SOURCE_CONTINUE;
}

static void run_both_subarray(ProfitCtx *ctx, bool focus_dc) {
    if (ctx->anim_timer != 0) {
        g_source_remove(ctx->anim_timer);
        ctx->anim_timer = 0;
        gtk_button_set_label(GTK_BUTTON(ctx->btn_play), "Oynat");
    }

    CommissionConfig comm = {
        .fixed_fee = gtk_spin_button_get_value(GTK_SPIN_BUTTON(ctx->spin_fixed_fee)),
        .percent_rate = gtk_spin_button_get_value(GTK_SPIN_BUTTON(ctx->spin_pct_fee)) / 100.0
    };

    sp_tracer_reset(&ctx->tracer_kadane);
    sp_tracer_reset(&ctx->tracer_dc);

    SpStatus kst = sp_kadane_price_series(&ctx->state->prices, &comm, &ctx->res_kadane, &ctx->tracer_kadane);
    SpStatus dst = sp_divide_conquer_price_series(&ctx->state->prices, &comm, &ctx->res_dc, &ctx->tracer_dc);
    if (kst != SP_OK || dst != SP_OK) return;

    ctx->state->last_kadane = ctx->res_kadane;
    ctx->state->last_dc = ctx->res_dc;
    ctx->state->has_subarray_cmp = true;
    ctx->viewing_dc = focus_dc;

    /* Update 4 KPI Cards */
    char v1[48], h1[64], v2[48], h2[64], v3[48], h3[64], v4[48], h4[64];
    snprintf(v1, sizeof(v1), "%+.2f TL", ctx->res_kadane.net_profit);
    snprintf(h1, sizeof(h1), "Brut: %+.2f TL", ctx->res_kadane.gross_profit);
    snprintf(v2, sizeof(v2), "Gun %zu", ctx->res_kadane.buy_day);
    snprintf(h2, sizeof(h2), "%s (%.2f TL)", ctx->state->prices.points[ctx->res_kadane.buy_day].date, ctx->res_kadane.buy_price);
    snprintf(v3, sizeof(v3), "Gun %zu", ctx->res_kadane.sell_day);
    snprintf(h3, sizeof(h3), "%s (%.2f TL)", ctx->state->prices.points[ctx->res_kadane.sell_day].date, ctx->res_kadane.sell_price);
    snprintf(v4, sizeof(v4), "%.1f us", ctx->res_kadane.metrics.elapsed_us);
    snprintf(h4, sizeof(h4), "D&C: %.1f us (%.1fx)", ctx->res_dc.metrics.elapsed_us,
             ctx->res_kadane.metrics.elapsed_us > 0.01 ? (ctx->res_dc.metrics.elapsed_us / ctx->res_kadane.metrics.elapsed_us) : 1.0);

    gtk_label_set_text(GTK_LABEL(ctx->kpi_profit), v1);
    gtk_label_set_text(GTK_LABEL(ctx->kpi_profit_hint), h1);
    gtk_label_set_text(GTK_LABEL(ctx->kpi_buy), v2);
    gtk_label_set_text(GTK_LABEL(ctx->kpi_buy_hint), h2);
    gtk_label_set_text(GTK_LABEL(ctx->kpi_sell), v3);
    gtk_label_set_text(GTK_LABEL(ctx->kpi_sell_hint), h3);
    gtk_label_set_text(GTK_LABEL(ctx->kpi_speed), v4);
    gtk_label_set_text(GTK_LABEL(ctx->kpi_speed_hint), h4);

    sp_ui_table_clear(ctx->grid_cmp);
    const char *hdrs[] = { "Metrik", "Kadane [O(n)]", "Divide & Conquer [O(n log n)]" };
    sp_ui_table_add_header(ctx->grid_cmp, hdrs, 3);

    char k1[48], d1[48], k2[48], d2[48], k3[48], d3[48], k4[48], d4[48];
    snprintf(k1, sizeof(k1), "%+.2f TL", ctx->res_kadane.gross_profit);
    snprintf(d1, sizeof(d1), "%+.2f TL", ctx->res_dc.gross_profit);
    snprintf(k2, sizeof(k2), "%.2f us", ctx->res_kadane.metrics.elapsed_us);
    snprintf(d2, sizeof(d2), "%.2f us", ctx->res_dc.metrics.elapsed_us);
    snprintf(k3, sizeof(k3), "0 B (O(1))");
    snprintf(d3, sizeof(d3), "%zu B (Derinlik %u)",
             ctx->res_dc.metrics.aux_peak_bytes + ctx->res_dc.metrics.stack_est_bytes,
             ctx->res_dc.metrics.max_recursion_depth);
    snprintf(k4, sizeof(k4), "%llu islem", (unsigned long long)ctx->res_kadane.metrics.operations);
    snprintf(d4, sizeof(d4), "%llu islem", (unsigned long long)ctx->res_dc.metrics.operations);

    const char *r1[] = { "Maksimum Brut Kazanc", k1, d1 };
    const char *r2[] = { "Calisma Suresi", k2, d2 };
    const char *r3[] = { "Ek Bellek / Yigin", k3, d3 };
    const char *r4[] = { "Temel Islem Sayisi", k4, d4 };
    sp_ui_table_add_row(ctx->grid_cmp, 1, r1, 3, "sp-tbl-pos");
    sp_ui_table_add_row(ctx->grid_cmp, 2, r2, 3, "sp-tbl-accent");
    sp_ui_table_add_row(ctx->grid_cmp, 3, r3, 3, NULL);
    sp_ui_table_add_row(ctx->grid_cmp, 4, r4, 3, NULL);

    bool match = fabs(ctx->res_kadane.gross_profit - ctx->res_dc.gross_profit) < 1e-6;
    gtk_label_set_text(GTK_LABEL(ctx->lbl_cmp_verify),
                       match ? "Dogrulama: Kadane ve Divide & Conquer birebir ayni maksimum kazanci uretti."
                             : "Uyari: Sonuc farki tespit edildi!");

    const AlgoGuideEntry *g = sp_algo_catalog_get(focus_dc ? ALGO_ID_DIVIDE_CONQUER : ALGO_ID_KADANE);
    char exp[1024];
    snprintf(exp, sizeof(exp), "%s\n\n%s",
             g ? g->explanation : "",
             focus_dc ? ctx->res_dc.summary_explanation : ctx->res_kadane.summary_explanation);
    gtk_label_set_text(GTK_LABEL(ctx->lbl_explanation), exp);

    AlgoTracer *tr = active_tracer(ctx);
    ctx->step_idx = (tr->count > 0) ? (tr->count - 1) : 0;
    update_profit_step_ui(ctx);
}

static void on_run_kadane(GtkButton *b, gpointer ud) { (void)b; run_both_subarray((ProfitCtx *)ud, false); }
static void on_run_dc(GtkButton *b, gpointer ud)     { (void)b; run_both_subarray((ProfitCtx *)ud, true); }

static void on_prev_step(GtkButton *b, gpointer ud) {
    (void)b; ProfitCtx *ctx = (ProfitCtx *)ud;
    if (ctx->step_idx > 0) { ctx->step_idx--; update_profit_step_ui(ctx); }
}

static void on_next_step(GtkButton *b, gpointer ud) {
    (void)b; ProfitCtx *ctx = (ProfitCtx *)ud;
    if (ctx->step_idx + 1 < active_tracer(ctx)->count) { ctx->step_idx++; update_profit_step_ui(ctx); }
}

static void on_play_step(GtkButton *b, gpointer ud) {
    ProfitCtx *ctx = (ProfitCtx *)ud;
    AlgoTracer *tr = active_tracer(ctx);
    if (tr->count == 0) return;
    if (ctx->anim_timer != 0) {
        g_source_remove(ctx->anim_timer);
        ctx->anim_timer = 0;
        gtk_button_set_label(b, "Oynat");
    } else {
        if (ctx->step_idx + 1 >= tr->count) ctx->step_idx = 0;
        ctx->anim_timer = g_timeout_add(260, on_profit_tick, ctx);
        gtk_button_set_label(b, "Duraklat");
    }
}

static void on_explain_active(GtkButton *b, gpointer ud) {
    (void)b;
    ProfitCtx *ctx = (ProfitCtx *)ud;
    if (ctx->viewing_dc) {
        sp_show_explain_dialog(ctx->state->window, ALGO_ID_DIVIDE_CONQUER, &ctx->tracer_dc, ctx->res_dc.summary_explanation);
    } else {
        sp_show_explain_dialog(ctx->state->window, ALGO_ID_KADANE, &ctx->tracer_kadane, ctx->res_kadane.summary_explanation);
    }
}

GtkWidget *sp_profit_view_create(AppState *state) {
    ProfitCtx *ctx = (ProfitCtx *)calloc(1, sizeof(ProfitCtx));
    ctx->state = state;
    state->profit_ctx = ctx;
    sp_tracer_init(&ctx->tracer_kadane, 1024);
    sp_tracer_init(&ctx->tracer_dc, 1024);

    GtkWidget *page = NULL;
    GtkWidget *scroll = sp_ui_page_scroll_new(&page);

    GtkWidget *btn_how = gtk_button_new_with_label("? Nasil Calisir");
    gtk_widget_add_css_class(btn_how, "sp-btn-ghost");
    g_signal_connect(btn_how, "clicked", G_CALLBACK(on_explain_active), ctx);

    gtk_box_append(GTK_BOX(page), sp_ui_page_header_new(
        "Maksimum Kazanc Penceresi", "", &ctx->lbl_series_info, btn_how));

    /* Clean Parameter Card */
    GtkWidget *ctrl_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_add_css_class(ctrl_card, "sp-card");

    GtkWidget *fields = sp_ui_flow_new(1, 4, 12, FALSE);
    ctx->spin_fixed_fee = gtk_spin_button_new_with_range(0.0, 500.0, 1.0);
    sp_ui_flow_append(fields, sp_ui_field_new("SABIT KOMISYON (TL)", ctx->spin_fixed_fee));

    ctx->spin_pct_fee = gtk_spin_button_new_with_range(0.0, 5.0, 0.05);
    gtk_spin_button_set_digits(GTK_SPIN_BUTTON(ctx->spin_pct_fee), 2);
    sp_ui_flow_append(fields, sp_ui_field_new("ORANSAL KOMISYON (%)", ctx->spin_pct_fee));

    GtkWidget *b_kad = gtk_button_new_with_label("Kadane Calistir [O(n)]");
    GtkWidget *b_dc  = gtk_button_new_with_label("Divide & Conquer [O(n log n)]");
    gtk_widget_add_css_class(b_kad, "sp-btn-primary");
    gtk_widget_add_css_class(b_dc, "sp-btn-success");
    g_signal_connect(b_kad, "clicked", G_CALLBACK(on_run_kadane), ctx);
    g_signal_connect(b_dc, "clicked", G_CALLBACK(on_run_dc), ctx);
    sp_ui_flow_append(fields, sp_ui_field_new("LINEER DP", b_kad));
    sp_ui_flow_append(fields, sp_ui_field_new("BOL VE YONET", b_dc));
    gtk_box_append(GTK_BOX(ctrl_card), fields);
    gtk_box_append(GTK_BOX(page), ctrl_card);

    /* 4 Clean KPI Cards */
    GtkWidget *kpis = sp_ui_flow_new(1, 4, 12, TRUE);
    sp_ui_flow_append(kpis, sp_ui_kpi_card_new("MAKSIMUM NET KAZANC", "-", "sp-kpi-positive", &ctx->kpi_profit, &ctx->kpi_profit_hint));
    sp_ui_flow_append(kpis, sp_ui_kpi_card_new("EN IYI ALIM GUNU", "-", "sp-kpi-accent", &ctx->kpi_buy, &ctx->kpi_buy_hint));
    sp_ui_flow_append(kpis, sp_ui_kpi_card_new("EN IYI SATIS GUNU", "-", "sp-kpi-value", &ctx->kpi_sell, &ctx->kpi_sell_hint));
    sp_ui_flow_append(kpis, sp_ui_kpi_card_new("KADANE HIZI", "-", "sp-kpi-amber", &ctx->kpi_speed, &ctx->kpi_speed_hint));
    gtk_box_append(GTK_BOX(page), kpis);

    /* Main Price Chart */
    GtkWidget *p_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_widget_add_css_class(p_card, "sp-card");
    ctx->draw_price = gtk_drawing_area_new();
    gtk_widget_set_hexpand(ctx->draw_price, TRUE);
    gtk_widget_set_size_request(ctx->draw_price, 240, 260);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(ctx->draw_price), draw_price_cb, ctx, NULL);
    gtk_box_append(GTK_BOX(p_card), ctx->draw_price);
    gtk_box_append(GTK_BOX(page), p_card);

    /* 2 Focused Tabs */
    GtkWidget *nb = gtk_notebook_new();
    gtk_widget_set_hexpand(nb, TRUE);
    gtk_box_append(GTK_BOX(page), nb);

    /* TAB 1: Comparison */
    GtkWidget *tab1 = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_set_margin_top(tab1, 10);
    GtkWidget *cmp_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_add_css_class(cmp_card, "sp-card");
    ctx->grid_cmp = sp_ui_table_new();
    gtk_box_append(GTK_BOX(cmp_card), ctx->grid_cmp);
    ctx->lbl_cmp_verify = sp_ui_wrap_label_new("", "sp-muted");
    gtk_box_append(GTK_BOX(cmp_card), ctx->lbl_cmp_verify);
    gtk_box_append(GTK_BOX(tab1), cmp_card);
    gtk_notebook_append_page(GTK_NOTEBOOK(nb), tab1, gtk_label_new("Kadane vs Divide & Conquer"));

    /* TAB 2: Step Animation & Explanation */
    GtkWidget *tab2 = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_set_margin_top(tab2, 10);
    GtkWidget *row_vis = sp_ui_flow_new(1, 2, 12, TRUE);

    GtkWidget *tr_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_add_css_class(tr_card, "sp-card");
    ctx->draw_trace = gtk_drawing_area_new();
    gtk_widget_set_hexpand(ctx->draw_trace, TRUE);
    gtk_widget_set_size_request(ctx->draw_trace, 220, 240);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(ctx->draw_trace), draw_profit_trace_cb, ctx, NULL);
    gtk_box_append(GTK_BOX(tr_card), ctx->draw_trace);

    GtkWidget *sc = sp_ui_flow_new(1, 4, 8, FALSE);
    GtkWidget *bp = gtk_button_new_with_label("< Onceki");
    ctx->btn_play = gtk_button_new_with_label("Oynat");
    GtkWidget *bn = gtk_button_new_with_label("Sonraki >");
    gtk_widget_add_css_class(bp, "sp-btn-secondary");
    gtk_widget_add_css_class(ctx->btn_play, "sp-btn-primary");
    gtk_widget_add_css_class(bn, "sp-btn-secondary");
    ctx->lbl_step_info = gtk_label_new("Adim 0 / 0");
    g_signal_connect(bp, "clicked", G_CALLBACK(on_prev_step), ctx);
    g_signal_connect(ctx->btn_play, "clicked", G_CALLBACK(on_play_step), ctx);
    g_signal_connect(bn, "clicked", G_CALLBACK(on_next_step), ctx);
    sp_ui_flow_append(sc, bp);
    sp_ui_flow_append(sc, ctx->btn_play);
    sp_ui_flow_append(sc, bn);
    sp_ui_flow_append(sc, ctx->lbl_step_info);
    gtk_box_append(GTK_BOX(tr_card), sc);
    sp_ui_flow_append(row_vis, tr_card);

    GtkWidget *ex_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_add_css_class(ex_card, "sp-card");
    gtk_box_append(GTK_BOX(ex_card), sp_ui_wrap_label_new("Algoritma Mantigi", "sp-section-title"));
    ctx->lbl_explanation = sp_ui_wrap_label_new("", NULL);
    gtk_box_append(GTK_BOX(ex_card), ctx->lbl_explanation);
    sp_ui_flow_append(row_vis, ex_card);

    gtk_box_append(GTK_BOX(tab2), row_vis);
    gtk_notebook_append_page(GTK_NOTEBOOK(nb), tab2, gtk_label_new("Adim Adim Animasyon"));

    sp_profit_view_refresh(state);
    run_both_subarray(ctx, false);
    return scroll;
}

void sp_profit_view_refresh(AppState *state) {
    if (!state || !state->profit_ctx) return;
    ProfitCtx *ctx = (ProfitCtx *)state->profit_ctx;
    char buf[256];
    snprintf(buf, sizeof(buf), "Aktif seri: %s (%zu gun) — Kadane O(n) ve Divide & Conquer O(n log n)",
             state->price_source_label, state->prices.count);
    gtk_label_set_text(GTK_LABEL(ctx->lbl_series_info), buf);
    gtk_widget_queue_draw(ctx->draw_price);
}
