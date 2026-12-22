#include "ui/views.h"
#include "algorithms/algo_catalog.h"
#include "algorithms/divide_conquer.h"
#include "algorithms/kadane.h"
#include "core/algo_trace.h"
#include "ui/charts.h"
#include "ui/explain_dialog.h"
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
    GtkWidget     *lbl_cmp_summary;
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
        gtk_label_set_text(GTK_LABEL(ctx->lbl_cmp_summary), "Yetersiz fiyat verisi (en az 2 gun gerekli).");
        return;
    }

    ctx->state->last_kadane = ctx->res_kadane;
    ctx->state->last_dc = ctx->res_dc;
    ctx->state->has_subarray_cmp = true;
    ctx->viewing_dc = focus_dc;

    bool match = fabs(ctx->res_kadane.gross_profit - ctx->res_dc.gross_profit) < 1e-6;
    char tbl[2048];
    snprintf(tbl, sizeof(tbl),
             "KADANE vs DIVIDE & CONQUER KARSILASTIRMASI (%s, %zu gun)\n"
             "-------------------------------------------------------------------------------------------\n"
             "Metrik                 | Kadane [O(n)]              | Divide & Conquer [O(n log n)]\n"
             "-------------------------------------------------------------------------------------------\n"
             "En Iyi Alis Gunu       | Gun %zu (%s, %.2f TL)  | Gun %zu (%s, %.2f TL)\n"
             "En Iyi Satis Gunu      | Gun %zu (%s, %.2f TL)  | Gun %zu (%s, %.2f TL)\n"
             "Brut Kazanc            | %+10.2f TL              | %+10.2f TL\n"
             "Net Kazanc (Komisyon)  | %+10.2f TL              | %+10.2f TL\n"
             "Calisma Suresi         | %9.3f us                | %9.3f us\n"
             "Ek Bellek (Aux/Stack)  | %zu B (O(1))               | %zu B (Derinlik=%u)\n"
             "Islem Sayisi           | %llu                       | %llu\n"
             "Kaydedilen Adim        | %zu                        | %zu\n"
             "-------------------------------------------------------------------------------------------\n"
             "DOGRULAMA: %s  %s",
             ctx->state->prices.symbol, ctx->state->prices.count,
             ctx->res_kadane.buy_day, ctx->state->prices.points[ctx->res_kadane.buy_day].date, ctx->res_kadane.buy_price,
             ctx->res_dc.buy_day, ctx->state->prices.points[ctx->res_dc.buy_day].date, ctx->res_dc.buy_price,
             ctx->res_kadane.sell_day, ctx->state->prices.points[ctx->res_kadane.sell_day].date, ctx->res_kadane.sell_price,
             ctx->res_dc.sell_day, ctx->state->prices.points[ctx->res_dc.sell_day].date, ctx->res_dc.sell_price,
             ctx->res_kadane.gross_profit, ctx->res_dc.gross_profit,
             ctx->res_kadane.net_profit, ctx->res_dc.net_profit,
             ctx->res_kadane.metrics.elapsed_us, ctx->res_dc.metrics.elapsed_us,
             ctx->res_kadane.metrics.aux_peak_bytes,
             ctx->res_dc.metrics.aux_peak_bytes + ctx->res_dc.metrics.stack_est_bytes,
             ctx->res_dc.metrics.max_recursion_depth,
             (unsigned long long)ctx->res_kadane.metrics.operations,
             (unsigned long long)ctx->res_dc.metrics.operations,
             ctx->tracer_kadane.count, ctx->tracer_dc.count,
             match ? "IKI ALGORITMA BIREBIR AYNI MAKSIMUM KAZANCI URETTI." : "FARK TESPIT EDILDI!",
             ctx->res_kadane.is_profitable ? "" : "| UYARI: Karlilik <= 0 (en az zararli aralik gosteriliyor).");

    gtk_label_set_text(GTK_LABEL(ctx->lbl_cmp_summary), tbl);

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
    (void)b;
    ProfitCtx *ctx = (ProfitCtx *)ud;
    if (ctx->step_idx > 0) { ctx->step_idx--; update_profit_step_ui(ctx); }
}

static void on_next_step(GtkButton *b, gpointer ud) {
    (void)b;
    ProfitCtx *ctx = (ProfitCtx *)ud;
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
    (void)b;
    ProfitCtx *ctx = (ProfitCtx *)ud;
    sp_show_explain_dialog(ctx->state->window, ALGO_ID_KADANE, &ctx->tracer_kadane, ctx->res_kadane.summary_explanation);
}

static void on_explain_dc(GtkButton *b, gpointer ud) {
    (void)b;
    ProfitCtx *ctx = (ProfitCtx *)ud;
    sp_show_explain_dialog(ctx->state->window, ALGO_ID_DIVIDE_CONQUER, &ctx->tracer_dc, ctx->res_dc.summary_explanation);
}

GtkWidget *sp_profit_view_create(AppState *state) {
    ProfitCtx *ctx = (ProfitCtx *)calloc(1, sizeof(ProfitCtx));
    ctx->state = state;
    state->profit_ctx = ctx;
    sp_tracer_init(&ctx->tracer_kadane, 1024);
    sp_tracer_init(&ctx->tracer_dc, 1024);

    GtkWidget *scroll = gtk_scrolled_window_new();
    GtkWidget *page = gtk_box_new(GTK_ORIENTATION_VERTICAL, 14);
    gtk_widget_add_css_class(page, "sp-page");
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroll), page);

    GtkWidget *title = gtk_label_new("Modul B — Maksimum Kazanc Penceresi (Kadane vs Divide & Conquer)");
    gtk_label_set_xalign(GTK_LABEL(title), 0.0f);
    gtk_widget_add_css_class(title, "sp-page-title");
    gtk_box_append(GTK_BOX(page), title);

    ctx->lbl_series_info = gtk_label_new("");
    gtk_label_set_xalign(GTK_LABEL(ctx->lbl_series_info), 0.0f);
    gtk_widget_add_css_class(ctx->lbl_series_info, "sp-page-subtitle");
    gtk_box_append(GTK_BOX(page), ctx->lbl_series_info);

    /* Controls */
    GtkWidget *ctrl = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_widget_add_css_class(ctrl, "sp-card");

    gtk_box_append(GTK_BOX(ctrl), gtk_label_new("Sabit Komisyon (TL):"));
    ctx->spin_fixed_fee = gtk_spin_button_new_with_range(0.0, 500.0, 1.0);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(ctx->spin_fixed_fee), 0.0);
    gtk_box_append(GTK_BOX(ctrl), ctx->spin_fixed_fee);

    gtk_box_append(GTK_BOX(ctrl), gtk_label_new("Oransal Komisyon (%):"));
    ctx->spin_pct_fee = gtk_spin_button_new_with_range(0.0, 5.0, 0.05);
    gtk_spin_button_set_digits(GTK_SPIN_BUTTON(ctx->spin_pct_fee), 2);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(ctx->spin_pct_fee), 0.0);
    gtk_box_append(GTK_BOX(ctrl), ctx->spin_pct_fee);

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

    gtk_box_append(GTK_BOX(ctrl), b_kad);
    gtk_box_append(GTK_BOX(ctrl), b_dc);
    gtk_box_append(GTK_BOX(ctrl), b_hk);
    gtk_box_append(GTK_BOX(ctrl), b_hd);
    gtk_box_append(GTK_BOX(page), ctrl);

    /* Price Graph Card */
    GtkWidget *p_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_widget_add_css_class(p_card, "sp-card");
    ctx->draw_price = gtk_drawing_area_new();
    gtk_widget_set_size_request(ctx->draw_price, -1, 270);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(ctx->draw_price), draw_price_cb, ctx, NULL);
    gtk_box_append(GTK_BOX(p_card), ctx->draw_price);
    gtk_box_append(GTK_BOX(page), p_card);

    /* Side-by-side Trace + Explanation */
    GtkWidget *row2 = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_box_set_homogeneous(GTK_BOX(row2), TRUE);

    GtkWidget *tr_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_add_css_class(tr_card, "sp-card");
    ctx->draw_trace = gtk_drawing_area_new();
    gtk_widget_set_size_request(ctx->draw_trace, -1, 240);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(ctx->draw_trace), draw_profit_trace_cb, ctx, NULL);
    gtk_box_append(GTK_BOX(tr_card), ctx->draw_trace);

    GtkWidget *sc = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    GtkWidget *bp = gtk_button_new_with_label("< Onceki");
    ctx->btn_play = gtk_button_new_with_label("Oynat");
    GtkWidget *bn = gtk_button_new_with_label("Sonraki >");
    gtk_widget_add_css_class(bp, "sp-btn-secondary");
    gtk_widget_add_css_class(ctx->btn_play, "sp-btn-primary");
    gtk_widget_add_css_class(bn, "sp-btn-secondary");
    ctx->lbl_step_info = gtk_label_new("Adim: 0 / 0");
    gtk_widget_set_hexpand(ctx->lbl_step_info, TRUE);
    gtk_label_set_xalign(GTK_LABEL(ctx->lbl_step_info), 1.0f);
    g_signal_connect(bp, "clicked", G_CALLBACK(on_prev_step), ctx);
    g_signal_connect(ctx->btn_play, "clicked", G_CALLBACK(on_play_step), ctx);
    g_signal_connect(bn, "clicked", G_CALLBACK(on_next_step), ctx);
    gtk_box_append(GTK_BOX(sc), bp);
    gtk_box_append(GTK_BOX(sc), ctx->btn_play);
    gtk_box_append(GTK_BOX(sc), bn);
    gtk_box_append(GTK_BOX(sc), ctx->lbl_step_info);
    gtk_box_append(GTK_BOX(tr_card), sc);
    gtk_box_append(GTK_BOX(row2), tr_card);

    GtkWidget *ex_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_add_css_class(ex_card, "sp-card");
    GtkWidget *et = gtk_label_new("Algoritma Aciklamasi ve Finansal Yorum");
    gtk_label_set_xalign(GTK_LABEL(et), 0.0f);
    gtk_widget_add_css_class(et, "sp-section-title");
    gtk_box_append(GTK_BOX(ex_card), et);
    ctx->lbl_explanation = gtk_label_new("Kadane veya Divide & Conquer butonuna basarak analizi baslatin.");
    gtk_label_set_xalign(GTK_LABEL(ctx->lbl_explanation), 0.0f);
    gtk_label_set_wrap(GTK_LABEL(ctx->lbl_explanation), TRUE);
    gtk_box_append(GTK_BOX(ex_card), ctx->lbl_explanation);
    gtk_box_append(GTK_BOX(row2), ex_card);
    gtk_box_append(GTK_BOX(page), row2);

    /* Comparison Table Card */
    GtkWidget *cmp_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_widget_add_css_class(cmp_card, "sp-card-accent");
    ctx->lbl_cmp_summary = gtk_label_new("Karsilastirma sonuclari burada gorunecektir.");
    gtk_label_set_xalign(GTK_LABEL(ctx->lbl_cmp_summary), 0.0f);
    gtk_label_set_selectable(GTK_LABEL(ctx->lbl_cmp_summary), TRUE);
    gtk_widget_add_css_class(ctx->lbl_cmp_summary, "sp-mono");
    gtk_box_append(GTK_BOX(cmp_card), ctx->lbl_cmp_summary);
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
