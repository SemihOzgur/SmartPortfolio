#include "ui/views.h"
#include "algorithms/algo_catalog.h"
#include "algorithms/fractional_knapsack.h"
#include "algorithms/greedy_01.h"
#include "algorithms/knapsack_dp.h"
#include "core/algo_trace.h"
#include "ui/charts.h"
#include "ui/explain_dialog.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    AppState        *state;
    GtkWidget       *spin_budget;
    GtkWidget       *spin_risk;
    GtkWidget       *spin_delta;
    GtkWidget       *combo_algo;
    GtkWidget       *chk_max_qty;
    GtkWidget       *lbl_dataset_info;

    /* 3-Column Result Panel */
    GtkWidget       *lbl_logic;
    GtkWidget       *draw_trace;
    GtkWidget       *lbl_step_counter;
    GtkWidget       *btn_play;
    GtkWidget       *lbl_results;
    GtkWidget       *lbl_metrics;
    GtkWidget       *draw_alloc;

    /* Comparison Tab */
    GtkWidget       *lbl_cmp_table;
    GtkWidget       *draw_cmp;

    /* Active single-run state */
    PortfolioResult  active_res;
    AlgoTracer       tracer;
    AlgoId           active_algo_id;
    size_t           step_idx;
    guint            anim_timer;
} PortfolioCtx;

static AlgoId selected_algo_id(PortfolioCtx *ctx) {
    guint sel = gtk_drop_down_get_selected(GTK_DROP_DOWN(ctx->combo_algo));
    switch (sel) {
        case 0: return ALGO_ID_KNAPSACK_DP;
        case 1: return ALGO_ID_FRACTIONAL_COST;
        case 2: return ALGO_ID_FRACTIONAL_RISK;
        case 3: return ALGO_ID_GREEDY_01;
        default: return ALGO_ID_KNAPSACK_DP;
    }
}

static void draw_pf_trace(GtkDrawingArea *a, cairo_t *cr, int w, int h, gpointer ud) {
    (void)a;
    PortfolioCtx *ctx = (PortfolioCtx *)ud;
    sp_chart_draw_trace_step(cr, w, h, &ctx->tracer, ctx->step_idx, ctx->active_res.algorithm_name);
}

static void draw_pf_alloc(GtkDrawingArea *a, cairo_t *cr, int w, int h, gpointer ud) {
    (void)a;
    PortfolioCtx *ctx = (PortfolioCtx *)ud;
    sp_chart_draw_portfolio_allocation(cr, w, h, &ctx->active_res);
}

static void draw_pf_cmp(GtkDrawingArea *a, cairo_t *cr, int w, int h, gpointer ud) {
    (void)a;
    PortfolioCtx *ctx = (PortfolioCtx *)ud;
    sp_chart_draw_portfolio_comparison(cr, w, h,
        ctx->state->has_portfolio_cmp ? &ctx->state->last_portfolio_cmp : NULL);
}

static void update_step_display(PortfolioCtx *ctx) {
    char buf[64];
    if (ctx->tracer.count > 0) {
        snprintf(buf, sizeof(buf), "Adim: %zu / %zu", ctx->step_idx + 1, ctx->tracer.count);
    } else {
        snprintf(buf, sizeof(buf), "Adim: 0 / 0");
    }
    gtk_label_set_text(GTK_LABEL(ctx->lbl_step_counter), buf);
    gtk_widget_queue_draw(ctx->draw_trace);
}

static gboolean on_pf_anim_tick(gpointer ud) {
    PortfolioCtx *ctx = (PortfolioCtx *)ud;
    if (ctx->tracer.count == 0 || ctx->step_idx + 1 >= ctx->tracer.count) {
        ctx->anim_timer = 0;
        gtk_button_set_label(GTK_BUTTON(ctx->btn_play), "Oynat");
        return G_SOURCE_REMOVE;
    }
    ctx->step_idx++;
    update_step_display(ctx);
    return G_SOURCE_CONTINUE;
}

static void on_pf_prev(GtkButton *b, gpointer ud) {
    (void)b;
    PortfolioCtx *ctx = (PortfolioCtx *)ud;
    if (ctx->step_idx > 0) {
        ctx->step_idx--;
        update_step_display(ctx);
    }
}

static void on_pf_next(GtkButton *b, gpointer ud) {
    (void)b;
    PortfolioCtx *ctx = (PortfolioCtx *)ud;
    if (ctx->step_idx + 1 < ctx->tracer.count) {
        ctx->step_idx++;
        update_step_display(ctx);
    }
}

static void on_pf_play(GtkButton *b, gpointer ud) {
    PortfolioCtx *ctx = (PortfolioCtx *)ud;
    if (ctx->tracer.count == 0) return;
    if (ctx->anim_timer != 0) {
        g_source_remove(ctx->anim_timer);
        ctx->anim_timer = 0;
        gtk_button_set_label(b, "Oynat");
    } else {
        if (ctx->step_idx + 1 >= ctx->tracer.count) ctx->step_idx = 0;
        ctx->anim_timer = g_timeout_add(320, on_pf_anim_tick, ctx);
        gtk_button_set_label(b, "Duraklat");
    }
}

static void on_run_single(GtkButton *b, gpointer ud) {
    (void)b;
    PortfolioCtx *ctx = (PortfolioCtx *)ud;
    if (ctx->anim_timer != 0) {
        g_source_remove(ctx->anim_timer);
        ctx->anim_timer = 0;
        gtk_button_set_label(GTK_BUTTON(ctx->btn_play), "Oynat");
    }

    double budget = gtk_spin_button_get_value(GTK_SPIN_BUTTON(ctx->spin_budget));
    double risk_lim = gtk_spin_button_get_value(GTK_SPIN_BUTTON(ctx->spin_risk));
    double delta = gtk_spin_button_get_value(GTK_SPIN_BUTTON(ctx->spin_delta));
    bool respect_qty = gtk_check_button_get_active(GTK_CHECK_BUTTON(ctx->chk_max_qty));

    ctx->state->current_budget = budget;
    ctx->state->current_risk_limit = risk_lim;

    AlgoId aid = selected_algo_id(ctx);
    ctx->active_algo_id = aid;
    sp_tracer_reset(&ctx->tracer);

    SpStatus st = SP_OK;
    if (aid == ALGO_ID_KNAPSACK_DP) {
        KnapsackDpConfig cfg = { budget, risk_lim, delta, 200000u };
        st = sp_knapsack_dp_solve(&ctx->state->assets, &cfg, &ctx->active_res, &ctx->tracer);
    } else if (aid == ALGO_ID_FRACTIONAL_COST) {
        FractionalKnapsackConfig cfg = { budget, risk_lim, FRACTIONAL_RATIO_RETURN_COST, respect_qty };
        st = sp_fractional_knapsack_solve(&ctx->state->assets, &cfg, &ctx->active_res, &ctx->tracer);
    } else if (aid == ALGO_ID_FRACTIONAL_RISK) {
        FractionalKnapsackConfig cfg = { budget, risk_lim, FRACTIONAL_RATIO_RETURN_RISK, respect_qty };
        st = sp_fractional_knapsack_solve(&ctx->state->assets, &cfg, &ctx->active_res, &ctx->tracer);
    } else {
        Greedy01Config cfg = { budget, risk_lim };
        st = sp_greedy_01_solve(&ctx->state->assets, &cfg, &ctx->active_res, &ctx->tracer);
    }

    if (st != SP_OK) {
        gtk_label_set_text(GTK_LABEL(ctx->lbl_results), sp_status_string(st));
        return;
    }

    const AlgoGuideEntry *guide = sp_algo_catalog_get(aid);
    char logic_buf[2048];
    snprintf(logic_buf, sizeof(logic_buf),
             "%s\n\nYaklasim: %s\nZaman: %s | Bellek: %s\nOptimalite: %s\n\n%s\n\nCalistirma Ozeti:\n%s",
             guide ? guide->name : ctx->active_res.algorithm_name,
             guide ? guide->paradigm : "-",
             guide ? guide->time_complexity : "-",
             guide ? guide->space_complexity : "-",
             guide ? guide->optimality : "-",
             guide ? guide->explanation : "",
             ctx->active_res.summary_explanation);
    gtk_label_set_text(GTK_LABEL(ctx->lbl_logic), logic_buf);

    /* Right panel: detailed financial output + selected assets */
    GString *gs = g_string_new("");
    g_string_append_printf(gs,
        "Algoritma: %s\n"
        "Toplam Sermaye:    %10.2f TL\n"
        "Kullanilan Sermaye:%10.2f TL\n"
        "Kalan Sermaye:     %10.2f TL\n"
        "Beklenen Getiri:  +%10.2f TL\n"
        "Secilen Varlik:    %zu / %zu uygun\n"
        "Agirlikli Ort Risk:%.1f / 100\n",
        ctx->active_res.algorithm_name,
        ctx->active_res.total_budget,
        ctx->active_res.used_capital,
        ctx->active_res.remaining_capital,
        ctx->active_res.total_expected_return,
        ctx->active_res.selection_count,
        ctx->active_res.eligible_count,
        ctx->active_res.weighted_avg_risk);

    if (aid == ALGO_ID_KNAPSACK_DP) {
        g_string_append_printf(gs, "DP Kapasite:       W=%zu (adim=%.0f TL)\n",
                               ctx->active_res.dp_capacity_units, ctx->active_res.scale_step);
    }

    g_string_append(gs, "\n--- Secilen Varliklar ---\n");
    size_t max_show = (ctx->active_res.selection_count > 18) ? 18 : ctx->active_res.selection_count;
    for (size_t i = 0; i < max_show; ++i) {
        const PortfolioSelection *s = &ctx->active_res.selections[i];
        g_string_append_printf(gs, "%2zu. %-7s | %8.0f TL | +%7.1f TL | %%%5.1f | Risk:%4.1f\n",
                               i + 1, s->symbol, s->allocated_capital,
                               s->expected_gain, s->fraction * 100.0, s->risk_score);
    }
    if (ctx->active_res.selection_count > max_show) {
        g_string_append_printf(gs, "... (+%zu varlik daha)\n", ctx->active_res.selection_count - max_show);
    }

    gtk_label_set_text(GTK_LABEL(ctx->lbl_results), gs->str);
    g_string_free(gs, TRUE);

    char met[256];
    snprintf(met, sizeof(met),
             "Gercek Calisma Suresi: %.3f ms (%.1f us)  |  Ek Bellek (Aux Peak): %.2f KB  |  "
             "Girdi Bellegi: %.2f KB  |  Islem Sayisi: %llu  |  Guncelleme: %llu",
             ctx->active_res.metrics.elapsed_us / 1000.0,
             ctx->active_res.metrics.elapsed_us,
             (double)ctx->active_res.metrics.aux_peak_bytes / 1024.0,
             (double)ctx->active_res.metrics.input_bytes / 1024.0,
             (unsigned long long)ctx->active_res.metrics.operations,
             (unsigned long long)ctx->active_res.metrics.swaps_or_writes);
    gtk_label_set_text(GTK_LABEL(ctx->lbl_metrics), met);

    ctx->step_idx = (ctx->tracer.count > 0) ? (ctx->tracer.count - 1) : 0;
    update_step_display(ctx);
    gtk_widget_queue_draw(ctx->draw_alloc);
    sp_app_state_notify_dashboard(ctx->state);
}

static void on_compare_all(GtkButton *b, gpointer ud) {
    (void)b;
    PortfolioCtx *ctx = (PortfolioCtx *)ud;
    double budget = gtk_spin_button_get_value(GTK_SPIN_BUTTON(ctx->spin_budget));
    double risk_lim = gtk_spin_button_get_value(GTK_SPIN_BUTTON(ctx->spin_risk));
    double delta = gtk_spin_button_get_value(GTK_SPIN_BUTTON(ctx->spin_delta));
    bool respect_qty = gtk_check_button_get_active(GTK_CHECK_BUTTON(ctx->chk_max_qty));

    ctx->state->current_budget = budget;
    ctx->state->current_risk_limit = risk_lim;

    if (sp_portfolio_compare_all(&ctx->state->assets, budget, risk_lim, delta, respect_qty,
                                 &ctx->state->last_portfolio_cmp) != SP_OK) {
        return;
    }
    ctx->state->has_portfolio_cmp = true;

    const PortfolioComparison *c = &ctx->state->last_portfolio_cmp;
    char tbl[2048];
    snprintf(tbl, sizeof(tbl),
             "AYNI VERI SETI (%zu varlik) VE AYNI BUTCE (%.0f TL, Risk <= %.1f) KARSILASTIRMASI\n"
             "---------------------------------------------------------------------------------------------------\n"
             "Algoritma                      | Model    | Toplam Getiri | Kullanilan  | Sure (ms) | Ek Bellek | Acik\n"
             "---------------------------------------------------------------------------------------------------\n"
             "0/1 Knapsack (DP)              | 0/1 Tam  | %10.2f TL | %9.0f TL | %9.3f | %7.1f KB | %%0.00 (Optimal)\n"
             "0/1 Greedy Sezgiseli           | 0/1 Tam  | %10.2f TL | %9.0f TL | %9.3f | %7.1f KB | %%%.2f\n"
             "Fractional (Getiri/Maliyet)    | Kesirli  | %10.2f TL | %9.0f TL | %9.3f | %7.1f KB | Kesirli Optimal\n"
             "Risk-Duyarli Greedy (G/Risk)   | Kesirli  | %10.2f TL | %9.0f TL | %9.3f | %7.1f KB | Risk Ort: %.1f\n"
             "---------------------------------------------------------------------------------------------------\n"
             "AKADEMIK NOT: Fractional Knapsack ve 0/1 Knapsack farkli matematiksel problemler cozer.\n"
             "Optimalite Acigi = ((DP - Greedy01) / DP) x 100 = %%%.2f (yalnizca ayni 0/1 kisiti altinda hesaplanir).",
             ctx->state->assets.count, budget, risk_lim,
             c->dp_01.total_expected_return, c->dp_01.used_capital,
             c->dp_01.metrics.elapsed_us / 1000.0, (double)c->dp_01.metrics.aux_peak_bytes / 1024.0,
             c->greedy_01.total_expected_return, c->greedy_01.used_capital,
             c->greedy_01.metrics.elapsed_us / 1000.0, (double)c->greedy_01.metrics.aux_peak_bytes / 1024.0,
             c->optimality_gap_pct,
             c->fractional_cost.total_expected_return, c->fractional_cost.used_capital,
             c->fractional_cost.metrics.elapsed_us / 1000.0, (double)c->fractional_cost.metrics.aux_peak_bytes / 1024.0,
             c->fractional_risk.total_expected_return, c->fractional_risk.used_capital,
             c->fractional_risk.metrics.elapsed_us / 1000.0, (double)c->fractional_risk.metrics.aux_peak_bytes / 1024.0,
             c->fractional_risk.weighted_avg_risk,
             c->optimality_gap_pct);

    gtk_label_set_text(GTK_LABEL(ctx->lbl_cmp_table), tbl);
    gtk_widget_queue_draw(ctx->draw_cmp);
    sp_app_state_notify_dashboard(ctx->state);
}

static void on_how_it_works(GtkButton *b, gpointer ud) {
    (void)b;
    PortfolioCtx *ctx = (PortfolioCtx *)ud;
    AlgoId aid = selected_algo_id(ctx);
    const AlgoTracer *tr = (ctx->active_algo_id == aid && ctx->tracer.count > 0) ? &ctx->tracer : NULL;
    const char *sum = (ctx->active_algo_id == aid) ? ctx->active_res.summary_explanation : NULL;
    sp_show_explain_dialog(ctx->state->window, aid, tr, sum);
}

GtkWidget *sp_portfolio_view_create(AppState *state) {
    PortfolioCtx *ctx = (PortfolioCtx *)calloc(1, sizeof(PortfolioCtx));
    ctx->state = state;
    state->portfolio_ctx = ctx;
    sp_portfolio_result_init(&ctx->active_res);
    sp_tracer_init(&ctx->tracer, 512);

    GtkWidget *scroll = gtk_scrolled_window_new();
    GtkWidget *page = gtk_box_new(GTK_ORIENTATION_VERTICAL, 14);
    gtk_widget_add_css_class(page, "sp-page");
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroll), page);

    GtkWidget *title = gtk_label_new("Modul A — Sermaye Kisitli Portfoy Optimizasyonu");
    gtk_label_set_xalign(GTK_LABEL(title), 0.0f);
    gtk_widget_add_css_class(title, "sp-page-title");
    gtk_box_append(GTK_BOX(page), title);

    ctx->lbl_dataset_info = gtk_label_new("");
    gtk_label_set_xalign(GTK_LABEL(ctx->lbl_dataset_info), 0.0f);
    gtk_widget_add_css_class(ctx->lbl_dataset_info, "sp-page-subtitle");
    gtk_box_append(GTK_BOX(page), ctx->lbl_dataset_info);

    /* Control Card */
    GtkWidget *ctrl = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_widget_add_css_class(ctrl, "sp-card");

    GtkWidget *b_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_box_append(GTK_BOX(b_box), gtk_label_new("Sermaye (TL)"));
    ctx->spin_budget = gtk_spin_button_new_with_range(1000.0, 5000000.0, 5000.0);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(ctx->spin_budget), state->current_budget);
    gtk_box_append(GTK_BOX(b_box), ctx->spin_budget);
    gtk_box_append(GTK_BOX(ctrl), b_box);

    GtkWidget *r_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_box_append(GTK_BOX(r_box), gtk_label_new("Risk Limiti (<=)"));
    ctx->spin_risk = gtk_spin_button_new_with_range(5.0, 100.0, 5.0);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(ctx->spin_risk), state->current_risk_limit);
    gtk_box_append(GTK_BOX(r_box), ctx->spin_risk);
    gtk_box_append(GTK_BOX(ctrl), r_box);

    GtkWidget *d_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_box_append(GTK_BOX(d_box), gtk_label_new("DP Adimi (TL)"));
    ctx->spin_delta = gtk_spin_button_new_with_range(1.0, 1000.0, 10.0);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(ctx->spin_delta), 10.0);
    gtk_box_append(GTK_BOX(d_box), ctx->spin_delta);
    gtk_box_append(GTK_BOX(ctrl), d_box);

    GtkWidget *a_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_widget_set_hexpand(a_box, TRUE);
    gtk_box_append(GTK_BOX(a_box), gtk_label_new("Algoritma Secimi"));
    const char *algo_items[] = {
        "0/1 Knapsack — Dynamic Programming [O(nW), Optimal]",
        "Fractional Knapsack — Greedy Getiri/Maliyet [O(n log n), Optimal Kesirli]",
        "Risk-Duyarli Greedy — Getiri/Risk [O(n log n), Sezgisel]",
        "0/1 Greedy Sezgiseli — Getiri/Maliyet [O(n log n), Adil 0/1 Karsilastirma]",
        NULL
    };
    ctx->combo_algo = gtk_drop_down_new_from_strings(algo_items);
    gtk_box_append(GTK_BOX(a_box), ctx->combo_algo);
    gtk_box_append(GTK_BOX(ctrl), a_box);

    ctx->chk_max_qty = gtk_check_button_new_with_label("Kesirli Max Miktar");
    gtk_box_append(GTK_BOX(ctrl), ctx->chk_max_qty);

    GtkWidget *btn_run = gtk_button_new_with_label("Algoritmayi Calistir");
    GtkWidget *btn_cmp = gtk_button_new_with_label("Tumunu Karsilastir");
    GtkWidget *btn_how = gtk_button_new_with_label("Nasil Calisir?");
    gtk_widget_add_css_class(btn_run, "sp-btn-primary");
    gtk_widget_add_css_class(btn_cmp, "sp-btn-success");
    gtk_widget_add_css_class(btn_how, "sp-btn-secondary");
    g_signal_connect(btn_run, "clicked", G_CALLBACK(on_run_single), ctx);
    g_signal_connect(btn_cmp, "clicked", G_CALLBACK(on_compare_all), ctx);
    g_signal_connect(btn_how, "clicked", G_CALLBACK(on_how_it_works), ctx);
    gtk_box_append(GTK_BOX(ctrl), btn_run);
    gtk_box_append(GTK_BOX(ctrl), btn_cmp);
    gtk_box_append(GTK_BOX(ctrl), btn_how);

    gtk_box_append(GTK_BOX(page), ctrl);

    /* Notebook: Single Run Inspector + Greedy vs DP Comparison */
    GtkWidget *nb = gtk_notebook_new();
    gtk_box_append(GTK_BOX(page), nb);

    /* TAB 1: 3-Column Execution & Explanation Panel */
    GtkWidget *tab1 = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_set_margin_top(tab1, 12);

    GtkWidget *cols = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_box_set_homogeneous(GTK_BOX(cols), TRUE);

    /* LEFT: Logic */
    GtkWidget *left_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_add_css_class(left_card, "sp-card");
    GtkWidget *lt = gtk_label_new("SOL: Algoritmanin Calisma Mantigi");
    gtk_label_set_xalign(GTK_LABEL(lt), 0.0f);
    gtk_widget_add_css_class(lt, "sp-section-title");
    gtk_box_append(GTK_BOX(left_card), lt);
    ctx->lbl_logic = gtk_label_new("Algoritmayi secip 'Algoritmayi Calistir' butonuna basin.");
    gtk_label_set_xalign(GTK_LABEL(ctx->lbl_logic), 0.0f);
    gtk_label_set_yalign(GTK_LABEL(ctx->lbl_logic), 0.0f);
    gtk_label_set_wrap(GTK_LABEL(ctx->lbl_logic), TRUE);
    gtk_box_append(GTK_BOX(left_card), ctx->lbl_logic);
    gtk_box_append(GTK_BOX(cols), left_card);

    /* CENTER: Step-by-step trace */
    GtkWidget *mid_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_add_css_class(mid_card, "sp-card");
    GtkWidget *mt = gtk_label_new("ORTA: Adim Adim Gercek Isleyis");
    gtk_label_set_xalign(GTK_LABEL(mt), 0.0f);
    gtk_widget_add_css_class(mt, "sp-section-title");
    gtk_box_append(GTK_BOX(mid_card), mt);

    ctx->draw_trace = gtk_drawing_area_new();
    gtk_widget_set_size_request(ctx->draw_trace, -1, 250);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(ctx->draw_trace), draw_pf_trace, ctx, NULL);
    gtk_box_append(GTK_BOX(mid_card), ctx->draw_trace);

    GtkWidget *step_ctrl = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    GtkWidget *bp = gtk_button_new_with_label("<");
    ctx->btn_play = gtk_button_new_with_label("Oynat");
    GtkWidget *bn = gtk_button_new_with_label(">");
    gtk_widget_add_css_class(bp, "sp-btn-secondary");
    gtk_widget_add_css_class(ctx->btn_play, "sp-btn-primary");
    gtk_widget_add_css_class(bn, "sp-btn-secondary");
    ctx->lbl_step_counter = gtk_label_new("Adim: 0 / 0");
    gtk_widget_set_hexpand(ctx->lbl_step_counter, TRUE);
    gtk_label_set_xalign(GTK_LABEL(ctx->lbl_step_counter), 1.0f);
    g_signal_connect(bp, "clicked", G_CALLBACK(on_pf_prev), ctx);
    g_signal_connect(ctx->btn_play, "clicked", G_CALLBACK(on_pf_play), ctx);
    g_signal_connect(bn, "clicked", G_CALLBACK(on_pf_next), ctx);
    gtk_box_append(GTK_BOX(step_ctrl), bp);
    gtk_box_append(GTK_BOX(step_ctrl), ctx->btn_play);
    gtk_box_append(GTK_BOX(step_ctrl), bn);
    gtk_box_append(GTK_BOX(step_ctrl), ctx->lbl_step_counter);
    gtk_box_append(GTK_BOX(mid_card), step_ctrl);
    gtk_box_append(GTK_BOX(cols), mid_card);

    /* RIGHT: Results */
    GtkWidget *right_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_add_css_class(right_card, "sp-card");
    GtkWidget *rt = gtk_label_new("SAG: Hesaplanan Sonuclar & Secilen Varliklar");
    gtk_label_set_xalign(GTK_LABEL(rt), 0.0f);
    gtk_widget_add_css_class(rt, "sp-section-title");
    gtk_box_append(GTK_BOX(right_card), rt);
    ctx->lbl_results = gtk_label_new("-");
    gtk_label_set_xalign(GTK_LABEL(ctx->lbl_results), 0.0f);
    gtk_label_set_yalign(GTK_LABEL(ctx->lbl_results), 0.0f);
    gtk_label_set_selectable(GTK_LABEL(ctx->lbl_results), TRUE);
    gtk_widget_add_css_class(ctx->lbl_results, "sp-mono");
    gtk_box_append(GTK_BOX(right_card), ctx->lbl_results);
    gtk_box_append(GTK_BOX(cols), right_card);

    gtk_box_append(GTK_BOX(tab1), cols);

    /* Allocation Chart */
    GtkWidget *alloc_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_widget_add_css_class(alloc_card, "sp-card");
    ctx->draw_alloc = gtk_drawing_area_new();
    gtk_widget_set_size_request(ctx->draw_alloc, -1, 220);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(ctx->draw_alloc), draw_pf_alloc, ctx, NULL);
    gtk_box_append(GTK_BOX(alloc_card), ctx->draw_alloc);
    gtk_box_append(GTK_BOX(tab1), alloc_card);

    /* Bottom Metrics Bar */
    GtkWidget *met_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_widget_add_css_class(met_card, "sp-card-accent");
    ctx->lbl_metrics = gtk_label_new("Performans metrikleri calistirma sonrasi burada gosterilir.");
    gtk_label_set_xalign(GTK_LABEL(ctx->lbl_metrics), 0.0f);
    gtk_widget_add_css_class(ctx->lbl_metrics, "sp-mono");
    gtk_box_append(GTK_BOX(met_card), ctx->lbl_metrics);
    gtk_box_append(GTK_BOX(tab1), met_card);

    gtk_notebook_append_page(GTK_NOTEBOOK(nb), tab1, gtk_label_new("Tekli Algoritma Inceleme"));

    /* TAB 2: Greedy vs DP Comparison */
    GtkWidget *tab2 = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_set_margin_top(tab2, 12);

    GtkWidget *cmp_tcard = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_add_css_class(cmp_tcard, "sp-card");
    ctx->lbl_cmp_table = gtk_label_new("Karsilastirma tablosunu olusturmak icin 'Tumunu Karsilastir' butonuna basin.");
    gtk_label_set_xalign(GTK_LABEL(ctx->lbl_cmp_table), 0.0f);
    gtk_label_set_selectable(GTK_LABEL(ctx->lbl_cmp_table), TRUE);
    gtk_widget_add_css_class(ctx->lbl_cmp_table, "sp-mono");
    gtk_box_append(GTK_BOX(cmp_tcard), ctx->lbl_cmp_table);
    gtk_box_append(GTK_BOX(tab2), cmp_tcard);

    GtkWidget *cmp_gcard = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_add_css_class(cmp_gcard, "sp-card");
    ctx->draw_cmp = gtk_drawing_area_new();
    gtk_widget_set_size_request(ctx->draw_cmp, -1, 290);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(ctx->draw_cmp), draw_pf_cmp, ctx, NULL);
    gtk_box_append(GTK_BOX(cmp_gcard), ctx->draw_cmp);
    gtk_box_append(GTK_BOX(tab2), cmp_gcard);

    gtk_notebook_append_page(GTK_NOTEBOOK(nb), tab2, gtk_label_new("Greedy vs Dynamic Programming (Optimalite Acigi)"));

    sp_portfolio_view_refresh(state);
    return scroll;
}

void sp_portfolio_view_refresh(AppState *state) {
    if (!state || !state->portfolio_ctx) return;
    PortfolioCtx *ctx = (PortfolioCtx *)state->portfolio_ctx;
    char buf[256];
    snprintf(buf, sizeof(buf), "Aktif Veri Seti: %s (%zu varlik) | 0/1 DP, 0/1 Greedy ve Fractional Knapsack",
             state->asset_source_label, state->assets.count);
    gtk_label_set_text(GTK_LABEL(ctx->lbl_dataset_info), buf);
}
