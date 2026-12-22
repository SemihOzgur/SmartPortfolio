#include "ui/views.h"
#include "algorithms/algo_catalog.h"
#include "algorithms/fractional_knapsack.h"
#include "algorithms/greedy_01.h"
#include "algorithms/knapsack_dp.h"
#include "core/algo_trace.h"
#include "ui/charts.h"
#include "ui/explain_dialog.h"
#include "ui/responsive.h"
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

    /* 3-Panel Result Area */
    GtkWidget       *lbl_logic;
    GtkWidget       *draw_trace;
    GtkWidget       *lbl_step_counter;
    GtkWidget       *btn_play;
    GtkWidget       *lbl_results_summary;
    GtkWidget       *grid_selected;
    GtkWidget       *lbl_metrics;
    GtkWidget       *draw_alloc;

    /* Comparison Tab */
    GtkWidget       *grid_cmp;
    GtkWidget       *lbl_cmp_note;
    GtkWidget       *draw_cmp;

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
    (void)b; PortfolioCtx *ctx = (PortfolioCtx *)ud;
    if (ctx->step_idx > 0) { ctx->step_idx--; update_step_display(ctx); }
}

static void on_pf_next(GtkButton *b, gpointer ud) {
    (void)b; PortfolioCtx *ctx = (PortfolioCtx *)ud;
    if (ctx->step_idx + 1 < ctx->tracer.count) { ctx->step_idx++; update_step_display(ctx); }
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
        gtk_label_set_text(GTK_LABEL(ctx->lbl_results_summary), sp_status_string(st));
        return;
    }

    const AlgoGuideEntry *guide = sp_algo_catalog_get(aid);
    char logic_buf[2048];
    snprintf(logic_buf, sizeof(logic_buf),
             "%s\nYaklasim: %s | Zaman: %s | Bellek: %s\nOptimalite: %s\n\n%s\n\n%s",
             guide ? guide->name : ctx->active_res.algorithm_name,
             guide ? guide->paradigm : "-",
             guide ? guide->time_complexity : "-",
             guide ? guide->space_complexity : "-",
             guide ? guide->optimality : "-",
             guide ? guide->explanation : "",
             ctx->active_res.summary_explanation);
    gtk_label_set_text(GTK_LABEL(ctx->lbl_logic), logic_buf);

    char sum_buf[512];
    if (aid == ALGO_ID_KNAPSACK_DP) {
        snprintf(sum_buf, sizeof(sum_buf),
                 "Toplam Sermaye: %.2f TL  |  Kullanilan: %.2f TL  |  Kalan: %.2f TL\n"
                 "Beklenen Getiri: +%.2f TL  |  Secilen: %zu / %zu uygun  |  Ort Risk: %.1f\n"
                 "DP Kapasite: W=%zu (Adim=%.0f TL)",
                 ctx->active_res.total_budget, ctx->active_res.used_capital,
                 ctx->active_res.remaining_capital, ctx->active_res.total_expected_return,
                 ctx->active_res.selection_count, ctx->active_res.eligible_count,
                 ctx->active_res.weighted_avg_risk,
                 ctx->active_res.dp_capacity_units, ctx->active_res.scale_step);
    } else {
        snprintf(sum_buf, sizeof(sum_buf),
                 "Toplam Sermaye: %.2f TL  |  Kullanilan: %.2f TL  |  Kalan: %.2f TL\n"
                 "Beklenen Getiri: +%.2f TL  |  Secilen: %zu / %zu uygun  |  Ort Risk: %.1f",
                 ctx->active_res.total_budget, ctx->active_res.used_capital,
                 ctx->active_res.remaining_capital, ctx->active_res.total_expected_return,
                 ctx->active_res.selection_count, ctx->active_res.eligible_count,
                 ctx->active_res.weighted_avg_risk);
    }
    gtk_label_set_text(GTK_LABEL(ctx->lbl_results_summary), sum_buf);

    /* Responsive selected assets grid */
    sp_ui_table_clear(ctx->grid_selected);
    const char *hdrs[] = { "Sembol", "Ayrilan (TL)", "Getiri (TL)", "Oran", "Risk" };
    sp_ui_table_add_header(ctx->grid_selected, hdrs, 5);
    size_t show = (ctx->active_res.selection_count > 16) ? 16 : ctx->active_res.selection_count;
    for (size_t i = 0; i < show; ++i) {
        const PortfolioSelection *s = &ctx->active_res.selections[i];
        char c1[32], c2[32], c3[24], c4[24];
        snprintf(c1, sizeof(c1), "%.0f", s->allocated_capital);
        snprintf(c2, sizeof(c2), "+%.1f", s->expected_gain);
        snprintf(c3, sizeof(c3), "%%%.1f", s->fraction * 100.0);
        snprintf(c4, sizeof(c4), "%.1f", s->risk_score);
        const char *row[] = { s->symbol, c1, c2, c3, c4 };
        sp_ui_table_add_row(ctx->grid_selected, (int)(i + 1), row, 5, NULL);
    }

    char met[256];
    snprintf(met, sizeof(met),
             "Sure: %.3f ms (%.1f us)  |  Ek Bellek (Aux): %.2f KB  |  Girdi: %.2f KB  |  Islem: %llu  |  Yazma: %llu",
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
    sp_ui_table_clear(ctx->grid_cmp);
    const char *hdrs[] = { "Algoritma", "Model", "Getiri (TL)", "Kullanilan", "Sure (ms)", "Ek Bellek", "Not / Acik" };
    sp_ui_table_add_header(ctx->grid_cmp, hdrs, 7);

    const PortfolioResult *arr[4] = { &c->dp_01, &c->greedy_01, &c->fractional_cost, &c->fractional_risk };
    const char *names[4] = { "0/1 Knapsack (DP)", "0/1 Greedy Sezgiseli", "Fractional (G/Maliyet)", "Greedy (G/Risk)" };
    const char *models[4] = { "0/1 Tam", "0/1 Tam", "Kesirli", "Kesirli" };

    for (int i = 0; i < 4; ++i) {
        char g_s[32], u_s[32], t_s[24], m_s[24], n_s[40];
        snprintf(g_s, sizeof(g_s), "+%.2f", arr[i]->total_expected_return);
        snprintf(u_s, sizeof(u_s), "%.0f TL", arr[i]->used_capital);
        snprintf(t_s, sizeof(t_s), "%.3f", arr[i]->metrics.elapsed_us / 1000.0);
        snprintf(m_s, sizeof(m_s), "%.1f KB", (double)arr[i]->metrics.aux_peak_bytes / 1024.0);
        if (i == 0) snprintf(n_s, sizeof(n_s), "%%0.00 (Optimal)");
        else if (i == 1) snprintf(n_s, sizeof(n_s), "Acik: %%%.2f", c->optimality_gap_pct);
        else if (i == 2) snprintf(n_s, sizeof(n_s), "Kesirli Optimal");
        else snprintf(n_s, sizeof(n_s), "Ort Risk: %.1f", arr[i]->weighted_avg_risk);
        const char *row[] = { names[i], models[i], g_s, u_s, t_s, m_s, n_s };
        sp_ui_table_add_row(ctx->grid_cmp, i + 1, row, 7, (i == 0) ? "sp-tbl-pos" : NULL);
    }

    char note[384];
    snprintf(note, sizeof(note),
             "Ayni %zu varlik ve %.0f TL butce (Risk <= %.1f) uzerinde calistirildi. "
             "AKADEMIK NOT: Fractional ve 0/1 farkli matematiksel problemler cozer. "
             "Optimalite Acigi = ((DP - 0/1 Greedy) / DP) x 100 = %%%.2f.",
             ctx->state->assets.count, budget, risk_lim, c->optimality_gap_pct);
    gtk_label_set_text(GTK_LABEL(ctx->lbl_cmp_note), note);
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

    GtkWidget *page = NULL;
    GtkWidget *scroll = sp_ui_page_scroll_new(&page);

    gtk_box_append(GTK_BOX(page), sp_ui_wrap_label_new("Modul A — Sermaye Kisitli Portfoy Optimizasyonu", "sp-page-title"));
    ctx->lbl_dataset_info = sp_ui_wrap_label_new("", "sp-page-subtitle");
    gtk_box_append(GTK_BOX(page), ctx->lbl_dataset_info);

    /* Responsive Control Card (2 wrapping FlowBox rows) */
    GtkWidget *ctrl_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_add_css_class(ctrl_card, "sp-card");

    GtkWidget *row1 = sp_ui_flow_new(1, 5, 10, FALSE);
    GtkWidget *b_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_box_append(GTK_BOX(b_box), gtk_label_new("Sermaye (TL)"));
    ctx->spin_budget = gtk_spin_button_new_with_range(1000.0, 5000000.0, 5000.0);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(ctx->spin_budget), state->current_budget);
    gtk_box_append(GTK_BOX(b_box), ctx->spin_budget);
    sp_ui_flow_append(row1, b_box);

    GtkWidget *r_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_box_append(GTK_BOX(r_box), gtk_label_new("Risk Limiti (<=)"));
    ctx->spin_risk = gtk_spin_button_new_with_range(5.0, 100.0, 5.0);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(ctx->spin_risk), state->current_risk_limit);
    gtk_box_append(GTK_BOX(r_box), ctx->spin_risk);
    sp_ui_flow_append(row1, r_box);

    GtkWidget *d_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_box_append(GTK_BOX(d_box), gtk_label_new("DP Adimi (TL)"));
    ctx->spin_delta = gtk_spin_button_new_with_range(1.0, 1000.0, 10.0);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(ctx->spin_delta), 10.0);
    gtk_box_append(GTK_BOX(d_box), ctx->spin_delta);
    sp_ui_flow_append(row1, d_box);

    GtkWidget *a_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_box_append(GTK_BOX(a_box), gtk_label_new("Algoritma Secimi"));
    const char *algo_items[] = {
        "0/1 Knapsack — DP [O(nW)]",
        "Fractional — Getiri/Maliyet [O(n log n)]",
        "Greedy — Getiri/Risk [Sezgisel]",
        "0/1 Greedy Sezgiseli [Adil 0/1]",
        NULL
    };
    ctx->combo_algo = gtk_drop_down_new_from_strings(algo_items);
    gtk_box_append(GTK_BOX(a_box), ctx->combo_algo);
    sp_ui_flow_append(row1, a_box);

    ctx->chk_max_qty = gtk_check_button_new_with_label("Kesirli Max Miktar");
    sp_ui_flow_append(row1, ctx->chk_max_qty);
    gtk_box_append(GTK_BOX(ctrl_card), row1);

    GtkWidget *row2 = sp_ui_flow_new(1, 3, 10, FALSE);
    GtkWidget *btn_run = gtk_button_new_with_label("Algoritmayi Calistir");
    GtkWidget *btn_cmp = gtk_button_new_with_label("Tumunu Karsilastir");
    GtkWidget *btn_how = gtk_button_new_with_label("Nasil Calisir?");
    gtk_widget_add_css_class(btn_run, "sp-btn-primary");
    gtk_widget_add_css_class(btn_cmp, "sp-btn-success");
    gtk_widget_add_css_class(btn_how, "sp-btn-secondary");
    g_signal_connect(btn_run, "clicked", G_CALLBACK(on_run_single), ctx);
    g_signal_connect(btn_cmp, "clicked", G_CALLBACK(on_compare_all), ctx);
    g_signal_connect(btn_how, "clicked", G_CALLBACK(on_how_it_works), ctx);
    sp_ui_flow_append(row2, btn_run);
    sp_ui_flow_append(row2, btn_cmp);
    sp_ui_flow_append(row2, btn_how);
    gtk_box_append(GTK_BOX(ctrl_card), row2);

    gtk_box_append(GTK_BOX(page), ctrl_card);

    /* Notebook */
    GtkWidget *nb = gtk_notebook_new();
    gtk_widget_set_hexpand(nb, TRUE);
    gtk_box_append(GTK_BOX(page), nb);

    /* TAB 1 */
    GtkWidget *tab1 = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_set_margin_top(tab1, 12);

    /* Responsive 3-card flow (3 cols when wide, 2 or 1 when narrow) */
    GtkWidget *cols = sp_ui_flow_new(1, 3, 12, TRUE);

    GtkWidget *left_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_add_css_class(left_card, "sp-card");
    gtk_box_append(GTK_BOX(left_card), sp_ui_wrap_label_new("SOL: Calisma Mantigi", "sp-section-title"));
    ctx->lbl_logic = sp_ui_wrap_label_new("Algoritmayi secip 'Algoritmayi Calistir' butonuna basin.", NULL);
    gtk_box_append(GTK_BOX(left_card), ctx->lbl_logic);
    sp_ui_flow_append(cols, left_card);

    GtkWidget *mid_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_add_css_class(mid_card, "sp-card");
    gtk_box_append(GTK_BOX(mid_card), sp_ui_wrap_label_new("ORTA: Adim Adim Gercek Isleyis", "sp-section-title"));
    ctx->draw_trace = gtk_drawing_area_new();
    gtk_widget_set_hexpand(ctx->draw_trace, TRUE);
    gtk_widget_set_size_request(ctx->draw_trace, 220, 240);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(ctx->draw_trace), draw_pf_trace, ctx, NULL);
    gtk_box_append(GTK_BOX(mid_card), ctx->draw_trace);

    GtkWidget *step_ctrl = sp_ui_flow_new(1, 4, 6, FALSE);
    GtkWidget *bp = gtk_button_new_with_label("<");
    ctx->btn_play = gtk_button_new_with_label("Oynat");
    GtkWidget *bn = gtk_button_new_with_label(">");
    gtk_widget_add_css_class(bp, "sp-btn-secondary");
    gtk_widget_add_css_class(ctx->btn_play, "sp-btn-primary");
    gtk_widget_add_css_class(bn, "sp-btn-secondary");
    ctx->lbl_step_counter = gtk_label_new("Adim: 0 / 0");
    g_signal_connect(bp, "clicked", G_CALLBACK(on_pf_prev), ctx);
    g_signal_connect(ctx->btn_play, "clicked", G_CALLBACK(on_pf_play), ctx);
    g_signal_connect(bn, "clicked", G_CALLBACK(on_pf_next), ctx);
    sp_ui_flow_append(step_ctrl, bp);
    sp_ui_flow_append(step_ctrl, ctx->btn_play);
    sp_ui_flow_append(step_ctrl, bn);
    sp_ui_flow_append(step_ctrl, ctx->lbl_step_counter);
    gtk_box_append(GTK_BOX(mid_card), step_ctrl);
    sp_ui_flow_append(cols, mid_card);

    GtkWidget *right_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_add_css_class(right_card, "sp-card");
    gtk_box_append(GTK_BOX(right_card), sp_ui_wrap_label_new("SAG: Hesaplanan Sonuclar", "sp-section-title"));
    ctx->lbl_results_summary = sp_ui_wrap_label_new("-", "sp-mono");
    gtk_box_append(GTK_BOX(right_card), ctx->lbl_results_summary);
    ctx->grid_selected = sp_ui_table_new();
    gtk_box_append(GTK_BOX(right_card), ctx->grid_selected);
    sp_ui_flow_append(cols, right_card);

    gtk_box_append(GTK_BOX(tab1), cols);

    GtkWidget *alloc_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_widget_add_css_class(alloc_card, "sp-card");
    ctx->draw_alloc = gtk_drawing_area_new();
    gtk_widget_set_hexpand(ctx->draw_alloc, TRUE);
    gtk_widget_set_size_request(ctx->draw_alloc, 240, 220);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(ctx->draw_alloc), draw_pf_alloc, ctx, NULL);
    gtk_box_append(GTK_BOX(alloc_card), ctx->draw_alloc);
    gtk_box_append(GTK_BOX(tab1), alloc_card);

    GtkWidget *met_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_widget_add_css_class(met_card, "sp-card-accent");
    ctx->lbl_metrics = sp_ui_wrap_label_new("Performans metrikleri calistirma sonrasi burada gosterilir.", "sp-mono");
    gtk_box_append(GTK_BOX(met_card), ctx->lbl_metrics);
    gtk_box_append(GTK_BOX(tab1), met_card);

    gtk_notebook_append_page(GTK_NOTEBOOK(nb), tab1, gtk_label_new("Tekli Algoritma Inceleme"));

    /* TAB 2 */
    GtkWidget *tab2 = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_set_margin_top(tab2, 12);

    GtkWidget *cmp_tcard = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_add_css_class(cmp_tcard, "sp-card");
    gtk_box_append(GTK_BOX(cmp_tcard), sp_ui_wrap_label_new("Greedy vs Dynamic Programming Karsilastirmasi", "sp-section-title"));
    ctx->grid_cmp = sp_ui_table_new();
    gtk_box_append(GTK_BOX(cmp_tcard), ctx->grid_cmp);
    ctx->lbl_cmp_note = sp_ui_wrap_label_new("Karsilastirma tablosu icin 'Tumunu Karsilastir' butonuna basin.", "sp-muted");
    gtk_box_append(GTK_BOX(cmp_tcard), ctx->lbl_cmp_note);
    gtk_box_append(GTK_BOX(tab2), cmp_tcard);

    GtkWidget *cmp_gcard = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_add_css_class(cmp_gcard, "sp-card");
    ctx->draw_cmp = gtk_drawing_area_new();
    gtk_widget_set_hexpand(ctx->draw_cmp, TRUE);
    gtk_widget_set_size_request(ctx->draw_cmp, 240, 280);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(ctx->draw_cmp), draw_pf_cmp, ctx, NULL);
    gtk_box_append(GTK_BOX(cmp_gcard), ctx->draw_cmp);
    gtk_box_append(GTK_BOX(tab2), cmp_gcard);

    gtk_notebook_append_page(GTK_NOTEBOOK(nb), tab2, gtk_label_new("Greedy vs DP (Optimalite Acigi)"));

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
