#include "ui/views.h"
#include "algorithms/algo_catalog.h"
#include "algorithms/merge_sort.h"
#include "algorithms/quick_sort.h"
#include "core/algo_trace.h"
#include "data/generator.h"
#include "ui/charts.h"
#include "ui/explain_dialog.h"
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
    GtkWidget  *lbl_cmp_table;
    GtkWidget  *lbl_step_info;
    GtkWidget  *btn_play;

    /* Real step replay snapshot for visual bar lab */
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
        /* For Merge Sort, sort the merged range [a..c] at each STEP_SORT_MERGE step to reflect real merge */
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
                      ? "Quick Sort Gercek Adim Animasyonu (Sari=Pivot, Kirmizi=Takas/Sinir)"
                      : "Merge Sort Gercek Adim Animasyonu (Yesil=Aktif Alt Dizi, Sari=Mid)";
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

    /* Generate fresh deterministic dataset of size n for fair comparison */
    AssetList base;
    sp_asset_list_init(&base);
    AssetGenConfig gcfg = sp_default_asset_gen_config(n, ctx->state->current_seed + (uint64_t)n);
    if (sp_generate_assets(&gcfg, &base) != SP_OK) {
        return;
    }

    /* Prepare 20-item real sample for visual step animation */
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

    /* Now run full-size N benchmark comparison (tracer == NULL for exact zero-overhead timing) */
    AssetList copy_m, copy_q;
    sp_asset_list_clone(&base, &copy_m);
    sp_asset_list_clone(&base, &copy_q);

    sp_merge_sort_assets(copy_m.items, n, key, dir, &ctx->last_merge, NULL);
    sp_quick_sort_assets(copy_q.items, n, key, dir, pstrat, ctx->state->current_seed, &ctx->last_quick, NULL);

    ctx->state->last_merge_sort = ctx->last_merge;
    ctx->state->last_quick_sort = ctx->last_quick;
    ctx->state->has_sort_cmp = true;

    char tbl[2048];
    snprintf(tbl, sizeof(tbl),
             "MERGE SORT vs QUICK SORT KARSILASTIRMASI (n = %zu kayit | Kriter: %s | Yon: %s)\n"
             "-------------------------------------------------------------------------------------------\n"
             "Metrik                    | Merge Sort (Kararli)       | %s\n"
             "-------------------------------------------------------------------------------------------\n"
             "Calisma Suresi            | %9.3f ms (%7.1f us) | %9.3f ms (%7.1f us)\n"
             "Ek Heap Bellegi (Aux)     | %9.2f KB [O(n)]        | %9.2f KB [In-Place O(1)]\n"
             "Cagri Yigini Derinligi    | %u (~%zu B)                | %u (~%zu B)\n"
             "Karsilastirma Sayisi      | %llu                       | %llu\n"
             "Yazma / Takas Sayisi      | %llu yazma                 | %llu takas\n"
             "Kararlilik (Stable)       | EVET                       | HAYIR\n"
             "Siralama Dogrulamasi      | %s                         | %s\n"
             "-------------------------------------------------------------------------------------------\n"
             "Gorsel Animasyon Orneklemi: Ilk %zu gercek kayit uzerinde %zu gercek algoritma adimi kaydedildi.",
             n, sp_sort_key_name(key), (dir == SORT_DESC) ? "Azalan" : "Artan",
             ctx->last_quick.algorithm_name,
             ctx->last_merge.metrics.elapsed_us / 1000.0, ctx->last_merge.metrics.elapsed_us,
             ctx->last_quick.metrics.elapsed_us / 1000.0, ctx->last_quick.metrics.elapsed_us,
             (double)ctx->last_merge.metrics.aux_peak_bytes / 1024.0,
             (double)ctx->last_quick.metrics.aux_peak_bytes / 1024.0,
             ctx->last_merge.metrics.max_recursion_depth, ctx->last_merge.metrics.stack_est_bytes,
             ctx->last_quick.metrics.max_recursion_depth, ctx->last_quick.metrics.stack_est_bytes,
             (unsigned long long)ctx->last_merge.metrics.operations,
             (unsigned long long)ctx->last_quick.metrics.operations,
             (unsigned long long)ctx->last_merge.metrics.swaps_or_writes,
             (unsigned long long)ctx->last_quick.metrics.swaps_or_writes,
             ctx->last_merge.verified_sorted ? "DOGRULANDI" : "HATA",
             ctx->last_quick.verified_sorted ? "DOGRULANDI" : "HATA",
             vn, ctx->tracer.count);

    gtk_label_set_text(GTK_LABEL(ctx->lbl_cmp_table), tbl);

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

    GtkWidget *scroll = gtk_scrolled_window_new();
    GtkWidget *page = gtk_box_new(GTK_ORIENTATION_VERTICAL, 14);
    gtk_widget_add_css_class(page, "sp-page");
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroll), page);

    GtkWidget *title = gtk_label_new("Modul C — Siralama Algoritmalari (Merge Sort vs Quick Sort)");
    gtk_label_set_xalign(GTK_LABEL(title), 0.0f);
    gtk_widget_add_css_class(title, "sp-page-title");
    gtk_box_append(GTK_BOX(page), title);

    GtkWidget *sub = gtk_label_new(
        "100'den 50.000 finansal kayda kadar gercek siralama performansi, kararlilik ve adim animasyonu.");
    gtk_label_set_xalign(GTK_LABEL(sub), 0.0f);
    gtk_widget_add_css_class(sub, "sp-page-subtitle");
    gtk_box_append(GTK_BOX(page), sub);

    /* Controls */
    GtkWidget *ctrl = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_widget_add_css_class(ctrl, "sp-card");

    const char *sizes[] = { "100", "1.000", "5.000", "10.000", "25.000", "50.000", NULL };
    ctx->combo_size = gtk_drop_down_new_from_strings(sizes);
    gtk_drop_down_set_selected(GTK_DROP_DOWN(ctx->combo_size), 5); /* Default 50.000 */

    const char *keys[] = { "Islem Hacmi", "Risk Skoru", "Beklenen Getiri", "Varlik Fiyati", NULL };
    ctx->combo_key = gtk_drop_down_new_from_strings(keys);

    const char *dirs[] = { "Azalan", "Artan", NULL };
    ctx->combo_dir = gtk_drop_down_new_from_strings(dirs);

    const char *pivots[] = { "Median-of-Three", "Random Pivot", "Last Element", NULL };
    ctx->combo_pivot = gtk_drop_down_new_from_strings(pivots);

    gtk_box_append(GTK_BOX(ctrl), gtk_label_new("Veri:"));
    gtk_box_append(GTK_BOX(ctrl), ctx->combo_size);
    gtk_box_append(GTK_BOX(ctrl), gtk_label_new("Kriter:"));
    gtk_box_append(GTK_BOX(ctrl), ctx->combo_key);
    gtk_box_append(GTK_BOX(ctrl), ctx->combo_dir);
    gtk_box_append(GTK_BOX(ctrl), gtk_label_new("Pivot:"));
    gtk_box_append(GTK_BOX(ctrl), ctx->combo_pivot);

    GtkWidget *b_m = gtk_button_new_with_label("Merge Sort");
    GtkWidget *b_q = gtk_button_new_with_label("Quick Sort");
    GtkWidget *b_hm = gtk_button_new_with_label("Merge Nasil?");
    GtkWidget *b_hq = gtk_button_new_with_label("Quick Nasil?");
    gtk_widget_add_css_class(b_m, "sp-btn-primary");
    gtk_widget_add_css_class(b_q, "sp-btn-success");
    gtk_widget_add_css_class(b_hm, "sp-btn-secondary");
    gtk_widget_add_css_class(b_hq, "sp-btn-secondary");
    g_signal_connect(b_m, "clicked", G_CALLBACK(on_run_merge), ctx);
    g_signal_connect(b_q, "clicked", G_CALLBACK(on_run_quick), ctx);
    g_signal_connect(b_hm, "clicked", G_CALLBACK(on_how_merge), ctx);
    g_signal_connect(b_hq, "clicked", G_CALLBACK(on_how_quick), ctx);

    gtk_box_append(GTK_BOX(ctrl), b_m);
    gtk_box_append(GTK_BOX(ctrl), b_q);
    gtk_box_append(GTK_BOX(ctrl), b_hm);
    gtk_box_append(GTK_BOX(ctrl), b_hq);
    gtk_box_append(GTK_BOX(page), ctrl);

    /* Dual Visual Lab: Bars + Trace Steps */
    GtkWidget *vis_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_box_set_homogeneous(GTK_BOX(vis_row), TRUE);

    GtkWidget *bar_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_add_css_class(bar_card, "sp-card");
    ctx->draw_bars = gtk_drawing_area_new();
    gtk_widget_set_size_request(ctx->draw_bars, -1, 260);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(ctx->draw_bars), draw_sort_bars_cb, ctx, NULL);
    gtk_box_append(GTK_BOX(bar_card), ctx->draw_bars);

    GtkWidget *ac = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    GtkWidget *bp = gtk_button_new_with_label("< Onceki");
    ctx->btn_play = gtk_button_new_with_label("Oynat");
    GtkWidget *bn = gtk_button_new_with_label("Sonraki >");
    gtk_widget_add_css_class(bp, "sp-btn-secondary");
    gtk_widget_add_css_class(ctx->btn_play, "sp-btn-primary");
    gtk_widget_add_css_class(bn, "sp-btn-secondary");
    ctx->lbl_step_info = gtk_label_new("Adim: 0 / 0");
    gtk_widget_set_hexpand(ctx->lbl_step_info, TRUE);
    gtk_label_set_xalign(GTK_LABEL(ctx->lbl_step_info), 1.0f);
    g_signal_connect(bp, "clicked", G_CALLBACK(on_sort_prev), ctx);
    g_signal_connect(ctx->btn_play, "clicked", G_CALLBACK(on_sort_play), ctx);
    g_signal_connect(bn, "clicked", G_CALLBACK(on_sort_next), ctx);
    gtk_box_append(GTK_BOX(ac), bp);
    gtk_box_append(GTK_BOX(ac), ctx->btn_play);
    gtk_box_append(GTK_BOX(ac), bn);
    gtk_box_append(GTK_BOX(ac), ctx->lbl_step_info);
    gtk_box_append(GTK_BOX(bar_card), ac);
    gtk_box_append(GTK_BOX(vis_row), bar_card);

    GtkWidget *tr_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_add_css_class(tr_card, "sp-card");
    ctx->draw_trace = gtk_drawing_area_new();
    gtk_widget_set_size_request(ctx->draw_trace, -1, 290);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(ctx->draw_trace), draw_sort_trace_cb, ctx, NULL);
    gtk_box_append(GTK_BOX(tr_card), ctx->draw_trace);
    gtk_box_append(GTK_BOX(vis_row), tr_card);

    gtk_box_append(GTK_BOX(page), vis_row);

    /* Large Dataset Comparison Card */
    GtkWidget *cmp_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_widget_add_css_class(cmp_card, "sp-card-accent");
    ctx->lbl_cmp_table = gtk_label_new("Merge Sort veya Quick Sort butonuna basarak 50.000 kayda kadar karsilastirma yapin.");
    gtk_label_set_xalign(GTK_LABEL(ctx->lbl_cmp_table), 0.0f);
    gtk_label_set_selectable(GTK_LABEL(ctx->lbl_cmp_table), TRUE);
    gtk_widget_add_css_class(ctx->lbl_cmp_table, "sp-mono");
    gtk_box_append(GTK_BOX(cmp_card), ctx->lbl_cmp_table);
    gtk_box_append(GTK_BOX(page), cmp_card);

    return scroll;
}

void sp_sorting_view_refresh(AppState *state) {
    (void)state;
}
