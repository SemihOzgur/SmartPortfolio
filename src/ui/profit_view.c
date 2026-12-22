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
        snprintf(buf, sizeof(buf), "Adim: %zu / %zu", ctx->step_idx + 1, tr->count);
    } else {
        snprintf(buf, sizeof(buf), "Adim: 0 / 0");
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
    if (kst != SP_OK || dst != SP_OK) {
        gtk_label_set_text(GTK_LABEL(ctx->lbl_cmp_verify), "Yetersiz fiyat verisi (en az 2 gun gerekli).");
        return;
    }

    ctx->state->last_kadane = ctx->res_kadane;
    ctx->state->last_dc = ctx->res_dc;
    ctx->state->has_subarray_cmp = true;
    ctx->viewing_dc = focus_dc;

    sp_ui_table_clear(ctx->grid_cmp);
    const char *hdrs[] = { "Metrik", "Kadane [O(n)]", "Divide & Conquer [O(n log n)]" };
    sp_ui_table_add_header(ctx->grid_cmp, hdrs, 3);

    char k1[64], d1[64], k2[64], d2[64], k3[48], d3[48], k4[48], d4[48];
    char k5[48], d5[48], k6[48], d6[48], k7[48], d7[48];
    snprintf(k1, sizeof(k1), "Gun %zu (%s, %.2f TL)", ctx->res_kadane.buy_day,
             ctx->state->prices.points[ctx->res_kadane.buy_day].date, ctx->res_kadane.buy_price);
    snprintf(d1, sizeof(d1), "Gun %zu (%s, %.2f TL)", ctx->res_dc.buy_day,
             ctx->state->prices.points[ctx->res_dc.buy_day].date, ctx->res_dc.buy_price);
    snprintf(k2, sizeof(k2), "Gun %zu (%s, %.2f TL)", ctx->res_kadane.sell_day,
             ctx->state->prices.points[ctx->res_kadane.sell_day].date, ctx->res_kadane.sell_price);
    snprintf(d2, sizeof(d2), "Gun %zu (%s, %.2f TL)", ctx->res_dc.sell_day,
             ctx->state->prices.points[ctx->res_dc.sell_day].date, ctx->res_dc.sell_price);
    snprintf(k3, sizeof(k3), "%+.2f TL", ctx->res_kadane.gross_profit);
    snprintf(d3, sizeof(d3), "%+.2f TL", ctx->res_dc.gross_profit);
    snprintf(k4, sizeof(k4), "%+.2f TL", ctx->res_kadane.net_profit);
    snprintf(d4, sizeof(d4), "%+.2f TL", ctx->res_dc.net_profit);
    snprintf(k5, sizeof(k5), "%.3f us", ctx->res_kadane.metrics.elapsed_us);
    snprintf(d5, sizeof(d5), "%.3f us", ctx->res_dc.metrics.elapsed_us);
    snprintf(k6, sizeof(k6), "%zu B (O(1))", ctx->res_kadane.metrics.aux_peak_bytes);
    snprintf(d6, sizeof(d6), "%zu B (Derinlik=%u)",
             ctx->res_dc.metrics.aux_peak_bytes + ctx->res_dc.metrics.stack_est_bytes,
             ctx->res_dc.metrics.max_recursion_depth);
    snprintf(k7, sizeof(k7), "%llu islem (%zu adim)",
             (unsigned long long)ctx->res_kadane.metrics.operations, ctx->tracer_kadane.count);
    snprintf(d7, sizeof(d7), "%llu islem (%zu adim)",
             (unsigned long long)ctx->res_dc.metrics.operations, ctx->tracer_dc.count);

    const char *r1[] = { "En Iyi Alis Gunu", k1, d1 };
    const char *r2[] = { "En Iyi Satis Gunu", k2, d2 };
    const char *r3[] = { "Brut Kazanc", k3, d3 };
    const char *r4[] = { "Net Kazanc (Komisyon)", k4, d4 };
    const char *r5[] = { "Calisma Suresi", k5, d5 };
    const char *r6[] = { "Ek Bellek / Yigin", k6, d6 };
    const char *r7[] = { "Islem / Adim Sayisi", k7, d7 };
    sp_ui_table_add_row(ctx->grid_cmp, 1, r1, 3, NULL);
    sp_ui_table_add_row(ctx->grid_cmp, 2, r2, 3, NULL);
    sp_ui_table_add_row(ctx->grid_cmp, 3, r3, 3, "sp-tbl-pos");
    sp_ui_table_add_row(ctx->grid_cmp, 4, r4, 3, NULL);
    sp_ui_table_add_row(ctx->grid_cmp, 5, r5, 3, "sp-tbl-accent");
    sp_ui_table_add_row(ctx->grid_cmp, 6, r6, 3, NULL);
    sp_ui_table_add_row(ctx->grid_cmp, 7, r7, 3, NULL);

    bool match = fabs(ctx->res_kadane.gross_profit - ctx->res_dc.gross_profit) < 1e-6;
    char ver[256];
    snprintf(ver, sizeof(ver), "DOGRULAMA: %s%s",
             match ? "Iki algoritma birebir ayni maksimum kazanci uretti." : "Fark tespit edildi!",
             ctx->res_kadane.is_profitable ? "" : " | UYARI: Karlilik <= 0 (en az zararli aralik).");
    gtk_label_set_text(GTK_LABEL(ctx->lbl_cmp_verify), ver);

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

static void on_explain_kadane(GtkButton *b, gpointer ud) {
    (void)b; ProfitCtx *ctx = (ProfitCtx *)ud;
    sp_show_explain_dialog(ctx->state->window, ALGO_ID_KADANE, &ctx->tracer_kadane, ctx->res_kadane.summary_explanation);
}

static void on_explain_dc(GtkButton *b, gpointer ud) {
    (void)b; ProfitCtx *ctx = (ProfitCtx *)ud;
    sp_show_explain_dialog(ctx->state->window, ALGO_ID_DIVIDE_CONQUER, &ctx->tracer_dc, ctx->res_dc.summary_explanation);
}

GtkWidget *sp_profit_view_create(AppState *state) {
    ProfitCtx *ctx = (ProfitCtx *)calloc(1, sizeof(ProfitCtx));
    ctx->state = state;
    state->profit_ctx = ctx;
    sp_tracer_init(&ctx->tracer_kadane, 1024);
    sp_tracer_init(&ctx->tracer_dc, 1024);

    GtkWidget *page = NULL;
    GtkWidget *scroll = sp_ui_page_scroll_new(&page);

    gtk_box_append(GTK_BOX(page), sp_ui_wrap_label_new(
        "Modul B — Maksimum Kazanc Penceresi (Kadane vs Divide & Conquer)", "sp-page-title"));
    ctx->lbl_series_info = sp_ui_wrap_label_new("", "sp-page-subtitle");
    gtk_box_append(GTK_BOX(page), ctx->lbl_series_info);

    /* Responsive Controls Card */
    GtkWidget *ctrl_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_add_css_class(ctrl_card, "sp-card");

    GtkWidget *row1 = sp_ui_flow_new(1, 4, 10, FALSE);
    GtkWidget *f1 = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_box_append(GTK_BOX(f1), gtk_label_new("Sabit Komisyon (TL):"));
    ctx->spin_fixed_fee = gtk_spin_button_new_with_range(0.0, 500.0, 1.0);
    gtk_box_append(GTK_BOX(f1), ctx->spin_fixed_fee);
    sp_ui_flow_append(row1, f1);

    GtkWidget *f2 = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_box_append(GTK_BOX(f2), gtk_label_new("Oransal (%):"));
    ctx->spin_pct_fee = gtk_spin_button_new_with_range(0.0, 5.0, 0.05);
    gtk_spin_button_set_digits(GTK_SPIN_BUTTON(ctx->spin_pct_fee), 2);
    gtk_box_append(GTK_BOX(f2), ctx->spin_pct_fee);
    sp_ui_flow_append(row1, f2);
    gtk_box_append(GTK_BOX(ctrl_card), row1);

    GtkWidget *row2 = sp_ui_flow_new(1, 4, 8, FALSE);
    GtkWidget *b_kad = gtk_button_new_with_label("Kadane Calistir [O(n)]");
    GtkWidget *b_dc  = gtk_button_new_with_label("Divide & Conquer [O(n log n)]");
    GtkWidget *b_hk  = gtk_button_new_with_label("Kadane Nasil Calisir?");
    GtkWidget *b_hd  = gtk_button_new_with_label("D&C Nasil Calisir?");
    gtk_widget_add_css_class(b_kad, "sp-btn-primary");
    gtk_widget_add_css_class(b_dc, "sp-btn-success");
    gtk_widget_add_css_class(b_hk, "sp-btn-secondary");
    gtk_widget_add_css_class(b_hd, "sp-btn-secondary");
    g_signal_connect(b_kad, "clicked", G_CALLBACK(on_run_kadane), ctx);
    g_signal_connect(b_dc, "clicked", G_CALLBACK(on_run_dc), ctx);
    g_signal_connect(b_hk, "clicked", G_CALLBACK(on_explain_kadane), ctx);
    g_signal_connect(b_hd, "clicked", G_CALLBACK(on_explain_dc), ctx);
    sp_ui_flow_append(row2, b_kad);
    sp_ui_flow_append(row2, b_dc);
    sp_ui_flow_append(row2, b_hk);
    sp_ui_flow_append(row2, b_hd);
    gtk_box_append(GTK_BOX(ctrl_card), row2);
    gtk_box_append(GTK_BOX(page), ctrl_card);

    /* Price Graph Card */
    GtkWidget *p_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_widget_add_css_class(p_card, "sp-card");
    ctx->draw_price = gtk_drawing_area_new();
    gtk_widget_set_hexpand(ctx->draw_price, TRUE);
    gtk_widget_set_size_request(ctx->draw_price, 240, 260);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(ctx->draw_price), draw_price_cb, ctx, NULL);
    gtk_box_append(GTK_BOX(p_card), ctx->draw_price);
    gtk_box_append(GTK_BOX(page), p_card);

    /* Responsive Dual Panel: Trace + Explanation */
    GtkWidget *row_vis = sp_ui_flow_new(1, 2, 12, TRUE);

    GtkWidget *tr_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_add_css_class(tr_card, "sp-card");
    ctx->draw_trace = gtk_drawing_area_new();
    gtk_widget_set_hexpand(ctx->draw_trace, TRUE);
    gtk_widget_set_size_request(ctx->draw_trace, 220, 240);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(ctx->draw_trace), draw_profit_trace_cb, ctx, NULL);
    gtk_box_append(GTK_BOX(tr_card), ctx->draw_trace);

    GtkWidget *sc = sp_ui_flow_new(1, 4, 6, FALSE);
    GtkWidget *bp = gtk_button_new_with_label("< Onceki");
    ctx->btn_play = gtk_button_new_with_label("Oynat");
    GtkWidget *bn = gtk_button_new_with_label("Sonraki >");
    gtk_widget_add_css_class(bp, "sp-btn-secondary");
    gtk_widget_add_css_class(ctx->btn_play, "sp-btn-primary");
    gtk_widget_add_css_class(bn, "sp-btn-secondary");
    ctx->lbl_step_info = gtk_label_new("Adim: 0 / 0");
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
    gtk_box_append(GTK_BOX(ex_card), sp_ui_wrap_label_new("Algoritma Aciklamasi ve Finansal Yorum", "sp-section-title"));
    ctx->lbl_explanation = sp_ui_wrap_label_new("Kadane veya Divide & Conquer butonuna basarak analizi baslatin.", NULL);
    gtk_box_append(GTK_BOX(ex_card), ctx->lbl_explanation);
    sp_ui_flow_append(row_vis, ex_card);
    gtk_box_append(GTK_BOX(page), row_vis);

    /* Responsive Comparison Grid Card */
    GtkWidget *cmp_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_add_css_class(cmp_card, "sp-card-accent");
    gtk_box_append(GTK_BOX(cmp_card), sp_ui_wrap_label_new("Kadane vs Divide & Conquer Karsilastirma Tablosu", "sp-section-title"));
    ctx->grid_cmp = sp_ui_table_new();
    gtk_box_append(GTK_BOX(cmp_card), ctx->grid_cmp);
    ctx->lbl_cmp_verify = sp_ui_wrap_label_new("Karsilastirma sonuclari burada dogrulanir.", "sp-muted");
    gtk_box_append(GTK_BOX(cmp_card), ctx->lbl_cmp_verify);
    gtk_box_append(GTK_BOX(page), cmp_card);

    sp_profit_view_refresh(state);
    return scroll;
}

void sp_profit_view_refresh(AppState *state) {
    if (!state || !state->profit_ctx) return;
    ProfitCtx *ctx = (ProfitCtx *)state->profit_ctx;
    char buf[256];
    snprintf(buf, sizeof(buf), "Aktif Fiyat Serisi: %s (%zu gun) | Fark dizisi uzunlugu: %zu",
             state->price_source_label, state->prices.count,
             (state->prices.count > 0) ? (state->prices.count - 1) : 0);
    gtk_label_set_text(GTK_LABEL(ctx->lbl_series_info), buf);
    gtk_widget_queue_draw(ctx->draw_price);
}
