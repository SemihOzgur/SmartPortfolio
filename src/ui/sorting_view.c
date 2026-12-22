#include "ui/views.h"
#include "algorithms/algo_catalog.h"
#include "algorithms/merge_sort.h"
#include "algorithms/quick_sort.h"
#include "core/algo_trace.h"
#include "data/generator.h"
#include "ui/charts.h"
#include "ui/explain_dialog.h"
#include "ui/responsive.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SORT_VIS_N 20

typedef struct {
    AppState   *state;
    GtkWidget  *combo_size;
    GtkWidget  *combo_key;
    GtkWidget  *combo_dir;
    GtkWidget  *combo_pivot;
    GtkWidget  *draw_bars;
    GtkWidget  *draw_trace;
    GtkWidget  *grid_cmp;
    GtkWidget  *lbl_cmp_note;
    GtkWidget  *lbl_step_info;
    GtkWidget  *btn_play;

    double      vis_initial[SORT_VIS_N];
    double      vis_current[SORT_VIS_N];
    char        vis_syms[SORT_VIS_N][16];
    const char *vis_sym_ptrs[SORT_VIS_N];
    size_t      vis_count;

    AlgoTracer  tracer;
    bool        vis_is_quick;
    size_t      step_idx;
    guint       anim_timer;
    SortResult  last_merge;
    SortResult  last_quick;
} SortingCtx;

static size_t selected_sort_size(SortingCtx *ctx) {
    static const size_t kSizes[] = { 100, 1000, 5000, 10000, 25000, 50000 };
    guint idx = gtk_drop_down_get_selected(GTK_DROP_DOWN(ctx->combo_size));
    return (idx < 6) ? kSizes[idx] : 1000;
}

static AssetSortKey selected_sort_key(SortingCtx *ctx) {
    guint idx = gtk_drop_down_get_selected(GTK_DROP_DOWN(ctx->combo_key));
    return (idx <= 3) ? (AssetSortKey)idx : SORT_KEY_VOLUME;
}

static SortDirection selected_sort_dir(SortingCtx *ctx) {
    return (gtk_drop_down_get_selected(GTK_DROP_DOWN(ctx->combo_dir)) == 0) ? SORT_DESC : SORT_ASC;
}

static QuickSortPivotStrategy selected_pivot(SortingCtx *ctx) {
    guint idx = gtk_drop_down_get_selected(GTK_DROP_DOWN(ctx->combo_pivot));
    return (idx <= 2) ? (QuickSortPivotStrategy)idx : QUICKSORT_PIVOT_MEDIAN3;
}

static void recompute_bars_to_step(SortingCtx *ctx) {
    if (ctx->vis_count == 0) return;
    memcpy(ctx->vis_current, ctx->vis_initial, ctx->vis_count * sizeof(double));
    if (ctx->tracer.count == 0) return;

    size_t limit = (ctx->step_idx < ctx->tracer.count) ? ctx->step_idx : (ctx->tracer.count - 1);
    if (ctx->vis_is_quick) {
        for (size_t s = 0; s <= limit; ++s) {
            const AlgoStep *st = &ctx->tracer.steps[s];
            if (st->type == STEP_SORT_SWAP && st->a >= 0 && st->b >= 0 &&
                (size_t)st->a < ctx->vis_count && (size_t)st->b < ctx->vis_count) {
                double tmp = ctx->vis_current[st->a];
                ctx->vis_current[st->a] = ctx->vis_current[st->b];
                ctx->vis_current[st->b] = tmp;
            }
        }
    } else {
        SortDirection dir = selected_sort_dir(ctx);
        for (size_t s = 0; s <= limit; ++s) {
            const AlgoStep *st = &ctx->tracer.steps[s];
            if (st->type == STEP_SORT_MERGE && st->a >= 0 && st->c >= st->a && (size_t)st->c < ctx->vis_count) {
                for (int64_t i = st->a; i <= st->c; ++i) {
                    for (int64_t j = i + 1; j <= st->c; ++j) {
                        bool swap = (dir == SORT_ASC) ? (ctx->vis_current[i] > ctx->vis_current[j])
                                                      : (ctx->vis_current[i] < ctx->vis_current[j]);
                        if (swap) {
                            double tmp = ctx->vis_current[i];
                            ctx->vis_current[i] = ctx->vis_current[j];
                            ctx->vis_current[j] = tmp;
                        }
                    }
                }
            }
        }
    }
}

static void draw_sort_bars_cb(GtkDrawingArea *a, cairo_t *cr, int w, int h, gpointer ud) {
    (void)a;
    SortingCtx *ctx = (SortingCtx *)ud;
    int hl_a = -1, hl_b = -1, hl_c = -1;
    if (ctx->tracer.count > 0 && ctx->step_idx < ctx->tracer.count) {
        const AlgoStep *st = &ctx->tracer.steps[ctx->step_idx];
        hl_a = (int)st->a;
        hl_b = (int)st->b;
        hl_c = (int)st->c;
        if (st->type == STEP_SORT_SWAP) {
            hl_c = hl_b;
            hl_b = -1;
        }
    }
    const char *ttl = ctx->vis_is_quick
                      ? "Quick Sort Gercek Adim Animasyonu (Sari=Pivot, Kirmizi=Takas)"
                      : "Merge Sort Gercek Adim Animasyonu (Yesil=Alt Dizi, Sari=Mid)";
    sp_chart_draw_sort_bars(cr, w, h, ctx->vis_current, ctx->vis_sym_ptrs, ctx->vis_count,
                            hl_a, hl_b, hl_c, ttl);
}

static void draw_sort_trace_cb(GtkDrawingArea *a, cairo_t *cr, int w, int h, gpointer ud) {
    (void)a;
    SortingCtx *ctx = (SortingCtx *)ud;
    sp_chart_draw_trace_step(cr, w, h, &ctx->tracer, ctx->step_idx,
                             ctx->vis_is_quick ? "Quick Sort Partition / Pivot Adimlari"
                                               : "Merge Sort Bolme / Birlestirme Adimlari");
}

static void update_sort_step_ui(SortingCtx *ctx) {
    recompute_bars_to_step(ctx);
    char buf[64];
    if (ctx->tracer.count > 0) {
        snprintf(buf, sizeof(buf), "Adim: %zu / %zu", ctx->step_idx + 1, ctx->tracer.count);
    } else {
        snprintf(buf, sizeof(buf), "Adim: 0 / 0");
    }
    gtk_label_set_text(GTK_LABEL(ctx->lbl_step_info), buf);
    gtk_widget_queue_draw(ctx->draw_bars);
    gtk_widget_queue_draw(ctx->draw_trace);
}

static gboolean on_sort_tick(gpointer ud) {
    SortingCtx *ctx = (SortingCtx *)ud;
    if (ctx->tracer.count == 0 || ctx->step_idx + 1 >= ctx->tracer.count) {
        ctx->anim_timer = 0;
        gtk_button_set_label(GTK_BUTTON(ctx->btn_play), "Oynat");
        return G_SOURCE_REMOVE;
    }
    ctx->step_idx++;
    update_sort_step_ui(ctx);
    return G_SOURCE_CONTINUE;
}

static void run_sorting_experiment(SortingCtx *ctx, bool animate_quick) {
    if (ctx->anim_timer != 0) {
        g_source_remove(ctx->anim_timer);
        ctx->anim_timer = 0;
        gtk_button_set_label(GTK_BUTTON(ctx->btn_play), "Oynat");
    }

    size_t n = selected_sort_size(ctx);
    AssetSortKey key = selected_sort_key(ctx);
    SortDirection dir = selected_sort_dir(ctx);
    QuickSortPivotStrategy pstrat = selected_pivot(ctx);

    AssetList base;
    sp_asset_list_init(&base);
    AssetGenConfig gcfg = sp_default_asset_gen_config(n, ctx->state->current_seed + (uint64_t)n);
    if (sp_generate_assets(&gcfg, &base) != SP_OK) return;

    size_t vn = (base.count < SORT_VIS_N) ? base.count : SORT_VIS_N;
    Asset vis_arr[SORT_VIS_N];
    ctx->vis_count = vn;
    for (size_t i = 0; i < vn; ++i) {
        vis_arr[i] = base.items[i];
        ctx->vis_initial[i] = sp_asset_sort_value(&base.items[i], key);
        snprintf(ctx->vis_syms[i], sizeof(ctx->vis_syms[i]), "%s", base.items[i].symbol);
        ctx->vis_sym_ptrs[i] = ctx->vis_syms[i];
    }

    ctx->vis_is_quick = animate_quick;
    sp_tracer_reset(&ctx->tracer);
    SortResult vis_res;
    if (animate_quick) {
        sp_quick_sort_assets(vis_arr, vn, key, dir, pstrat, ctx->state->current_seed, &vis_res, &ctx->tracer);
    } else {
        sp_merge_sort_assets(vis_arr, vn, key, dir, &vis_res, &ctx->tracer);
    }

    AssetList copy_m, copy_q;
    sp_asset_list_clone(&base, &copy_m);
    sp_asset_list_clone(&base, &copy_q);

    sp_merge_sort_assets(copy_m.items, n, key, dir, &ctx->last_merge, NULL);
    sp_quick_sort_assets(copy_q.items, n, key, dir, pstrat, ctx->state->current_seed, &ctx->last_quick, NULL);

    ctx->state->last_merge_sort = ctx->last_merge;
    ctx->state->last_quick_sort = ctx->last_quick;
    ctx->state->has_sort_cmp = true;

    sp_ui_table_clear(ctx->grid_cmp);
    const char *hdrs[] = { "Metrik", "Merge Sort (Kararli)", ctx->last_quick.algorithm_name };
    sp_ui_table_add_header(ctx->grid_cmp, hdrs, 3);

    char m1[48], q1[48], m2[48], q2[48], m3[48], q3[48], m4[48], q4[48], m5[48], q5[48];
    snprintf(m1, sizeof(m1), "%.3f ms (%.0f us)", ctx->last_merge.metrics.elapsed_us / 1000.0, ctx->last_merge.metrics.elapsed_us);
    snprintf(q1, sizeof(q1), "%.3f ms (%.0f us)", ctx->last_quick.metrics.elapsed_us / 1000.0, ctx->last_quick.metrics.elapsed_us);
    snprintf(m2, sizeof(m2), "%.2f KB [O(n)]", (double)ctx->last_merge.metrics.aux_peak_bytes / 1024.0);
    snprintf(q2, sizeof(q2), "%.2f KB [In-Place O(1)]", (double)ctx->last_quick.metrics.aux_peak_bytes / 1024.0);
    snprintf(m3, sizeof(m3), "Derinlik %u (~%zu B)", ctx->last_merge.metrics.max_recursion_depth, ctx->last_merge.metrics.stack_est_bytes);
    snprintf(q3, sizeof(q3), "Derinlik %u (~%zu B)", ctx->last_quick.metrics.max_recursion_depth, ctx->last_quick.metrics.stack_est_bytes);
    snprintf(m4, sizeof(m4), "%llu", (unsigned long long)ctx->last_merge.metrics.operations);
    snprintf(q4, sizeof(q4), "%llu", (unsigned long long)ctx->last_quick.metrics.operations);
    snprintf(m5, sizeof(m5), "%llu yazma", (unsigned long long)ctx->last_merge.metrics.swaps_or_writes);
    snprintf(q5, sizeof(q5), "%llu takas", (unsigned long long)ctx->last_quick.metrics.swaps_or_writes);

    const char *r1[] = { "Calisma Suresi", m1, q1 };
    const char *r2[] = { "Ek Heap Bellegi", m2, q2 };
    const char *r3[] = { "Cagri Yigini", m3, q3 };
    const char *r4[] = { "Karsilastirma Sayisi", m4, q4 };
    const char *r5[] = { "Yazma / Takas", m5, q5 };
    const char *r6[] = { "Kararlilik (Stable)", "EVET", "HAYIR" };
    const char *r7[] = { "Siralama Dogrulamasi",
                         ctx->last_merge.verified_sorted ? "DOGRULANDI" : "HATA",
                         ctx->last_quick.verified_sorted ? "DOGRULANDI" : "HATA" };
    sp_ui_table_add_row(ctx->grid_cmp, 1, r1, 3, "sp-tbl-accent");
    sp_ui_table_add_row(ctx->grid_cmp, 2, r2, 3, NULL);
    sp_ui_table_add_row(ctx->grid_cmp, 3, r3, 3, NULL);
    sp_ui_table_add_row(ctx->grid_cmp, 4, r4, 3, NULL);
    sp_ui_table_add_row(ctx->grid_cmp, 5, r5, 3, NULL);
    sp_ui_table_add_row(ctx->grid_cmp, 6, r6, 3, NULL);
    sp_ui_table_add_row(ctx->grid_cmp, 7, r7, 3, "sp-tbl-pos");

    char note[256];
    snprintf(note, sizeof(note),
             "n=%zu kayit (%s, %s) uzerinde karsilastirildi. Gorsel animasyon ilk %zu gercek kayit (%zu adim) uzerinden oynatilir.",
             n, sp_sort_key_name(key), (dir == SORT_DESC) ? "Azalan" : "Artan", vn, ctx->tracer.count);
    gtk_label_set_text(GTK_LABEL(ctx->lbl_cmp_note), note);

    sp_asset_list_free(&copy_m);
    sp_asset_list_free(&copy_q);
    sp_asset_list_free(&base);

    ctx->step_idx = 0;
    update_sort_step_ui(ctx);
}

static void on_run_merge(GtkButton *b, gpointer ud) { (void)b; run_sorting_experiment((SortingCtx *)ud, false); }
static void on_run_quick(GtkButton *b, gpointer ud) { (void)b; run_sorting_experiment((SortingCtx *)ud, true); }

static void on_sort_prev(GtkButton *b, gpointer ud) {
    (void)b; SortingCtx *ctx = (SortingCtx *)ud;
    if (ctx->step_idx > 0) { ctx->step_idx--; update_sort_step_ui(ctx); }
}

static void on_sort_next(GtkButton *b, gpointer ud) {
    (void)b; SortingCtx *ctx = (SortingCtx *)ud;
    if (ctx->step_idx + 1 < ctx->tracer.count) { ctx->step_idx++; update_sort_step_ui(ctx); }
}

static void on_sort_play(GtkButton *b, gpointer ud) {
    SortingCtx *ctx = (SortingCtx *)ud;
    if (ctx->tracer.count == 0) return;
    if (ctx->anim_timer != 0) {
        g_source_remove(ctx->anim_timer);
        ctx->anim_timer = 0;
        gtk_button_set_label(b, "Oynat");
    } else {
        if (ctx->step_idx + 1 >= ctx->tracer.count) ctx->step_idx = 0;
        ctx->anim_timer = g_timeout_add(160, on_sort_tick, ctx);
        gtk_button_set_label(b, "Duraklat");
    }
}

static void on_how_merge(GtkButton *b, gpointer ud) {
    (void)b; SortingCtx *ctx = (SortingCtx *)ud;
    sp_show_explain_dialog(ctx->state->window, ALGO_ID_MERGE_SORT,
                           ctx->vis_is_quick ? NULL : &ctx->tracer,
                           ctx->last_merge.summary_explanation);
}

static void on_how_quick(GtkButton *b, gpointer ud) {
    (void)b; SortingCtx *ctx = (SortingCtx *)ud;
    sp_show_explain_dialog(ctx->state->window, ALGO_ID_QUICK_SORT,
                           ctx->vis_is_quick ? &ctx->tracer : NULL,
                           ctx->last_quick.summary_explanation);
}

GtkWidget *sp_sorting_view_create(AppState *state) {
    SortingCtx *ctx = (SortingCtx *)calloc(1, sizeof(SortingCtx));
    ctx->state = state;
    state->sorting_ctx = ctx;
    sp_tracer_init(&ctx->tracer, 1024);

    GtkWidget *page = NULL;
    GtkWidget *scroll = sp_ui_page_scroll_new(&page);

    gtk_box_append(GTK_BOX(page), sp_ui_wrap_label_new(
        "Modul C — Siralama Algoritmalari (Merge Sort vs Quick Sort)", "sp-page-title"));
    gtk_box_append(GTK_BOX(page), sp_ui_wrap_label_new(
        "100'den 50.000 finansal kayda kadar gercek siralama performansi, kararlilik ve adim animasyonu.",
        "sp-page-subtitle"));

    /* Responsive Controls Card */
    GtkWidget *ctrl_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_add_css_class(ctrl_card, "sp-card");

    GtkWidget *row1 = sp_ui_flow_new(1, 4, 10, FALSE);
    const char *sizes[] = { "100", "1.000", "5.000", "10.000", "25.000", "50.000", NULL };
    ctx->combo_size = gtk_drop_down_new_from_strings(sizes);
    gtk_drop_down_set_selected(GTK_DROP_DOWN(ctx->combo_size), 5);

    const char *keys[] = { "Islem Hacmi", "Risk Skoru", "Beklenen Getiri", "Varlik Fiyati", NULL };
    ctx->combo_key = gtk_drop_down_new_from_strings(keys);

    const char *dirs[] = { "Azalan", "Artan", NULL };
    ctx->combo_dir = gtk_drop_down_new_from_strings(dirs);

    const char *pivots[] = { "Median-of-Three", "Random Pivot", "Last Element", NULL };
    ctx->combo_pivot = gtk_drop_down_new_from_strings(pivots);

    GtkWidget *g1 = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_box_append(GTK_BOX(g1), gtk_label_new("Veri:")); gtk_box_append(GTK_BOX(g1), ctx->combo_size);
    sp_ui_flow_append(row1, g1);

    GtkWidget *g2 = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_box_append(GTK_BOX(g2), gtk_label_new("Kriter:")); gtk_box_append(GTK_BOX(g2), ctx->combo_key);
    sp_ui_flow_append(row1, g2);

    GtkWidget *g3 = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_box_append(GTK_BOX(g3), gtk_label_new("Yon:")); gtk_box_append(GTK_BOX(g3), ctx->combo_dir);
    sp_ui_flow_append(row1, g3);

    GtkWidget *g4 = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_box_append(GTK_BOX(g4), gtk_label_new("Pivot:")); gtk_box_append(GTK_BOX(g4), ctx->combo_pivot);
    sp_ui_flow_append(row1, g4);
    gtk_box_append(GTK_BOX(ctrl_card), row1);

    GtkWidget *row2 = sp_ui_flow_new(1, 4, 8, FALSE);
    GtkWidget *b_m = gtk_button_new_with_label("Merge Sort Calistir");
    GtkWidget *b_q = gtk_button_new_with_label("Quick Sort Calistir");
    GtkWidget *b_hm = gtk_button_new_with_label("Merge Nasil Calisir?");
    GtkWidget *b_hq = gtk_button_new_with_label("Quick Nasil Calisir?");
    gtk_widget_add_css_class(b_m, "sp-btn-primary");
    gtk_widget_add_css_class(b_q, "sp-btn-success");
    gtk_widget_add_css_class(b_hm, "sp-btn-secondary");
    gtk_widget_add_css_class(b_hq, "sp-btn-secondary");
    g_signal_connect(b_m, "clicked", G_CALLBACK(on_run_merge), ctx);
    g_signal_connect(b_q, "clicked", G_CALLBACK(on_run_quick), ctx);
    g_signal_connect(b_hm, "clicked", G_CALLBACK(on_how_merge), ctx);
    g_signal_connect(b_hq, "clicked", G_CALLBACK(on_how_quick), ctx);
    sp_ui_flow_append(row2, b_m);
    sp_ui_flow_append(row2, b_q);
    sp_ui_flow_append(row2, b_hm);
    sp_ui_flow_append(row2, b_hq);
    gtk_box_append(GTK_BOX(ctrl_card), row2);
    gtk_box_append(GTK_BOX(page), ctrl_card);

    /* Responsive Dual Visual Lab */
    GtkWidget *vis_flow = sp_ui_flow_new(1, 2, 12, TRUE);

    GtkWidget *bar_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_add_css_class(bar_card, "sp-card");
    ctx->draw_bars = gtk_drawing_area_new();
    gtk_widget_set_hexpand(ctx->draw_bars, TRUE);
    gtk_widget_set_size_request(ctx->draw_bars, 220, 250);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(ctx->draw_bars), draw_sort_bars_cb, ctx, NULL);
    gtk_box_append(GTK_BOX(bar_card), ctx->draw_bars);

    GtkWidget *ac = sp_ui_flow_new(1, 4, 6, FALSE);
    GtkWidget *bp = gtk_button_new_with_label("< Onceki");
    ctx->btn_play = gtk_button_new_with_label("Oynat");
    GtkWidget *bn = gtk_button_new_with_label("Sonraki >");
    gtk_widget_add_css_class(bp, "sp-btn-secondary");
    gtk_widget_add_css_class(ctx->btn_play, "sp-btn-primary");
    gtk_widget_add_css_class(bn, "sp-btn-secondary");
    ctx->lbl_step_info = gtk_label_new("Adim: 0 / 0");
    g_signal_connect(bp, "clicked", G_CALLBACK(on_sort_prev), ctx);
    g_signal_connect(ctx->btn_play, "clicked", G_CALLBACK(on_sort_play), ctx);
    g_signal_connect(bn, "clicked", G_CALLBACK(on_sort_next), ctx);
    sp_ui_flow_append(ac, bp);
    sp_ui_flow_append(ac, ctx->btn_play);
    sp_ui_flow_append(ac, bn);
    sp_ui_flow_append(ac, ctx->lbl_step_info);
    gtk_box_append(GTK_BOX(bar_card), ac);
    sp_ui_flow_append(vis_flow, bar_card);

    GtkWidget *tr_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_add_css_class(tr_card, "sp-card");
    ctx->draw_trace = gtk_drawing_area_new();
    gtk_widget_set_hexpand(ctx->draw_trace, TRUE);
    gtk_widget_set_size_request(ctx->draw_trace, 220, 280);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(ctx->draw_trace), draw_sort_trace_cb, ctx, NULL);
    gtk_box_append(GTK_BOX(tr_card), ctx->draw_trace);
    sp_ui_flow_append(vis_flow, tr_card);

    gtk_box_append(GTK_BOX(page), vis_flow);

    /* Responsive Comparison Grid Card */
    GtkWidget *cmp_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_add_css_class(cmp_card, "sp-card-accent");
    gtk_box_append(GTK_BOX(cmp_card), sp_ui_wrap_label_new("Merge Sort vs Quick Sort Karsilastirmasi", "sp-section-title"));
    ctx->grid_cmp = sp_ui_table_new();
    gtk_box_append(GTK_BOX(cmp_card), ctx->grid_cmp);
    ctx->lbl_cmp_note = sp_ui_wrap_label_new("Merge Sort veya Quick Sort butonuna basarak 50.000 kayda kadar karsilastirma yapin.", "sp-muted");
    gtk_box_append(GTK_BOX(cmp_card), ctx->lbl_cmp_note);
    gtk_box_append(GTK_BOX(page), cmp_card);

    return scroll;
}

void sp_sorting_view_refresh(AppState *state) {
    (void)state;
}
