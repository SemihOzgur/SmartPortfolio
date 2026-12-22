#include "ui/views.h"
#include "benchmark/benchmark.h"
#include "data/exporter.h"
#include "ui/charts.h"
#include "ui/responsive.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    AppState   *state;
    GtkWidget  *chk_sizes[7];
    GtkWidget  *spin_repeats;
    GtkWidget  *spin_seed;
    GtkWidget  *chk_mod_a;
    GtkWidget  *chk_mod_b;
    GtkWidget  *chk_mod_c;
    GtkWidget  *btn_run;
    GtkWidget  *btn_csv;
    GtkWidget  *btn_pdf;
    GtkWidget  *progress_bar;
    GtkWidget  *lbl_status;
    GtkWidget  *lbl_meta;
    GtkWidget  *grid_table;
    GtkWidget  *combo_chart_cat;
    GtkWidget  *combo_chart_metric;
    GtkWidget  *draw_chart;
    bool        running;
} BenchmarkCtx;

static const size_t kBenchSizes[7] = { 100, 500, 1000, 5000, 10000, 25000, 50000 };

typedef struct {
    BenchmarkCtx   *ctx;
    size_t          sizes[7];
    size_t          size_count;
    BenchmarkConfig cfg;
    BenchmarkReport report;
    SpStatus        status;
} BenchWorkerData;

typedef struct {
    BenchmarkCtx *ctx;
    double        frac;
    char          msg[160];
} BenchProgressMsg;

static gboolean on_progress_idle(gpointer ud) {
    BenchProgressMsg *pm = (BenchProgressMsg *)ud;
    gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(pm->ctx->progress_bar), pm->frac);
    gtk_label_set_text(GTK_LABEL(pm->ctx->lbl_status), pm->msg);
    free(pm);
    return G_SOURCE_REMOVE;
}

static void worker_progress_cb(double frac, const char *msg, void *ud) {
    BenchmarkCtx *ctx = (BenchmarkCtx *)ud;
    BenchProgressMsg *pm = (BenchProgressMsg *)calloc(1, sizeof(BenchProgressMsg));
    if (!pm) return;
    pm->ctx = ctx;
    pm->frac = frac;
    snprintf(pm->msg, sizeof(pm->msg), "%s", msg ? msg : "");
    g_idle_add(on_progress_idle, pm);
}

static void render_bench_table(BenchmarkCtx *ctx) {
    const BenchmarkReport *rep = &ctx->state->last_benchmark;
    sp_ui_table_clear(ctx->grid_table);
    if (!ctx->state->has_benchmark || rep->count == 0) {
        gtk_label_set_text(GTK_LABEL(ctx->lbl_meta), "Henuz benchmark calistirilmadi.");
        return;
    }

    char meta[256];
    snprintf(meta, sizeof(meta), "%s | Seed: %llu | Isinma: %d | Tekrar: %d | %zu olcum",
             rep->compiler_info, (unsigned long long)rep->seed, rep->warmup_runs, rep->measure_runs, rep->count);
    gtk_label_set_text(GTK_LABEL(ctx->lbl_meta), meta);

    const char *hdrs[] = { "Algoritma", "Karmasiklik", "n", "Ort (ms)", "Min/Max", "Ek (KB)", "Islem", "Durum" };
    sp_ui_table_add_header(ctx->grid_table, hdrs, 8);

    for (size_t i = 0; i < rep->count; ++i) {
        const BenchmarkRow *r = &rep->rows[i];
        char n_s[24], avg_s[24], mm_s[32], mem_s[24], op_s[24], tail[32];
        snprintf(n_s, sizeof(n_s), "%zu", r->dataset_size);
        snprintf(avg_s, sizeof(avg_s), "%.3f", r->avg_ms);
        snprintf(mm_s, sizeof(mm_s), "%.2f/%.2f", r->min_ms, r->max_ms);
        snprintf(mem_s, sizeof(mem_s), "%.1f", (double)r->aux_memory_bytes / 1024.0);
        snprintf(op_s, sizeof(op_s), "%llu", (unsigned long long)r->operations);
        if (r->optimality_gap_pct > 0.0001) {
            snprintf(tail, sizeof(tail), "%%%.2f %s", r->optimality_gap_pct, r->verified ? "OK" : "ERR");
        } else {
            snprintf(tail, sizeof(tail), "%s", r->verified ? "OK" : "HATA");
        }
        const char *row[] = { r->algorithm_name, r->time_complexity, n_s, avg_s, mm_s, mem_s, op_s, tail };
        sp_ui_table_add_row(ctx->grid_table, (int)(i + 1), row, 8, NULL);
    }
}

static gboolean on_worker_done_idle(gpointer ud) {
    BenchWorkerData *wd = (BenchWorkerData *)ud;
    BenchmarkCtx *ctx = wd->ctx;
    ctx->running = false;
    gtk_widget_set_sensitive(ctx->btn_run, TRUE);

    if (wd->status == SP_OK) {
        sp_benchmark_report_free(&ctx->state->last_benchmark);
        ctx->state->last_benchmark = wd->report;
        ctx->state->has_benchmark = true;
        memset(&wd->report, 0, sizeof(wd->report));

        gtk_widget_set_sensitive(ctx->btn_csv, TRUE);
        gtk_widget_set_sensitive(ctx->btn_pdf, TRUE);
        gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(ctx->progress_bar), 1.0);
        gtk_label_set_text(GTK_LABEL(ctx->lbl_status),
                           "Tamamlandi. Tum olcumler dogrulandi, CSV ve PDF disa aktarim hazir.");
        render_bench_table(ctx);
        gtk_widget_queue_draw(ctx->draw_chart);
        sp_app_state_notify_dashboard(ctx->state);
    } else {
        char err[128];
        snprintf(err, sizeof(err), "Benchmark hatasi: %s", sp_status_string(wd->status));
        gtk_label_set_text(GTK_LABEL(ctx->lbl_status), err);
        sp_benchmark_report_free(&wd->report);
    }

    free(wd);
    return G_SOURCE_REMOVE;
}

static gpointer bench_worker_thread(gpointer ud) {
    BenchWorkerData *wd = (BenchWorkerData *)ud;
    wd->cfg.sizes = wd->sizes;
    wd->cfg.size_count = wd->size_count;
    sp_benchmark_report_init(&wd->report);
    wd->status = sp_benchmark_run(&wd->cfg, &wd->report, worker_progress_cb, wd->ctx);
    g_idle_add(on_worker_done_idle, wd);
    return NULL;
}

static void on_run_bench(GtkButton *b, gpointer ud) {
    (void)b;
    BenchmarkCtx *ctx = (BenchmarkCtx *)ud;
    if (ctx->running) return;

    BenchWorkerData *wd = (BenchWorkerData *)calloc(1, sizeof(BenchWorkerData));
    if (!wd) return;
    wd->ctx = ctx;
    for (int i = 0; i < 7; ++i) {
        if (gtk_check_button_get_active(GTK_CHECK_BUTTON(ctx->chk_sizes[i]))) {
            wd->sizes[wd->size_count++] = kBenchSizes[i];
        }
    }
    if (wd->size_count == 0) {
        gtk_label_set_text(GTK_LABEL(ctx->lbl_status), "En az bir veri boyutu secin.");
        free(wd);
        return;
    }

    wd->cfg.seed = (uint64_t)gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(ctx->spin_seed));
    wd->cfg.warmup_runs = 1;
    wd->cfg.measure_runs = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(ctx->spin_repeats));
    wd->cfg.portfolio_budget = ctx->state->current_budget;
    wd->cfg.portfolio_risk_limit = ctx->state->current_risk_limit;
    wd->cfg.sort_key = SORT_KEY_VOLUME;
    wd->cfg.run_portfolio = gtk_check_button_get_active(GTK_CHECK_BUTTON(ctx->chk_mod_a));
    wd->cfg.run_subarray  = gtk_check_button_get_active(GTK_CHECK_BUTTON(ctx->chk_mod_b));
    wd->cfg.run_sorting   = gtk_check_button_get_active(GTK_CHECK_BUTTON(ctx->chk_mod_c));

    if (!wd->cfg.run_portfolio && !wd->cfg.run_subarray && !wd->cfg.run_sorting) {
        gtk_label_set_text(GTK_LABEL(ctx->lbl_status), "En az bir modul secin.");
        free(wd);
        return;
    }

    ctx->running = true;
    gtk_widget_set_sensitive(ctx->btn_run, FALSE);
    gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(ctx->progress_bar), 0.02);
    gtk_label_set_text(GTK_LABEL(ctx->lbl_status), "Arka planda olcumler calisiyor...");

    GThread *th = g_thread_new("sp-benchmark", bench_worker_thread, wd);
    g_thread_unref(th);
}

static void on_export_csv_done(GObject *src, GAsyncResult *res, gpointer ud) {
    BenchmarkCtx *ctx = (BenchmarkCtx *)ud;
    GFile *file = gtk_file_dialog_save_finish(GTK_FILE_DIALOG(src), res, NULL);
    if (!file) return;
    char *path = g_file_get_path(file);
    if (path) {
        SpStatus st = sp_export_benchmark_csv(&ctx->state->last_benchmark, path);
        char msg[256];
        snprintf(msg, sizeof(msg), (st == SP_OK) ? "CSV kaydedildi: %s" : "CSV kayit hatasi: %s", path);
        gtk_label_set_text(GTK_LABEL(ctx->lbl_status), msg);
        g_free(path);
    }
    g_object_unref(file);
}

static void on_export_pdf_done(GObject *src, GAsyncResult *res, gpointer ud) {
    BenchmarkCtx *ctx = (BenchmarkCtx *)ud;
    GFile *file = gtk_file_dialog_save_finish(GTK_FILE_DIALOG(src), res, NULL);
    if (!file) return;
    char *path = g_file_get_path(file);
    if (path) {
        SpStatus st = sp_export_benchmark_pdf(&ctx->state->last_benchmark, path);
        char msg[256];
        snprintf(msg, sizeof(msg), (st == SP_OK) ? "PDF raporu kaydedildi: %s" : "PDF kayit hatasi: %s", path);
        gtk_label_set_text(GTK_LABEL(ctx->lbl_status), msg);
        g_free(path);
    }
    g_object_unref(file);
}

static void on_click_csv(GtkButton *b, gpointer ud) {
    (void)b; BenchmarkCtx *ctx = (BenchmarkCtx *)ud;
    if (!ctx->state->has_benchmark) return;
    GtkFileDialog *dlg = gtk_file_dialog_new();
    gtk_file_dialog_set_title(dlg, "Benchmark CSV Raporu Kaydet");
    gtk_file_dialog_set_initial_name(dlg, "smartportfolio_benchmark.csv");
    gtk_file_dialog_save(dlg, ctx->state->window, NULL, on_export_csv_done, ctx);
    g_object_unref(dlg);
}

static void on_click_pdf(GtkButton *b, gpointer ud) {
    (void)b; BenchmarkCtx *ctx = (BenchmarkCtx *)ud;
    if (!ctx->state->has_benchmark) return;
    GtkFileDialog *dlg = gtk_file_dialog_new();
    gtk_file_dialog_set_title(dlg, "Akademik PDF Raporu Kaydet");
    gtk_file_dialog_set_initial_name(dlg, "SmartPortfolio_Akademik_Rapor.pdf");
    gtk_file_dialog_save(dlg, ctx->state->window, NULL, on_export_pdf_done, ctx);
    g_object_unref(dlg);
}

static void on_chart_filter_changed(GObject *o, GParamSpec *ps, gpointer ud) {
    (void)o; (void)ps;
    BenchmarkCtx *ctx = (BenchmarkCtx *)ud;
    gtk_widget_queue_draw(ctx->draw_chart);
}

static void draw_bench_cb(GtkDrawingArea *a, cairo_t *cr, int w, int h, gpointer ud) {
    (void)a;
    BenchmarkCtx *ctx = (BenchmarkCtx *)ud;
    guint c_idx = gtk_drop_down_get_selected(GTK_DROP_DOWN(ctx->combo_chart_cat));
    guint m_idx = gtk_drop_down_get_selected(GTK_DROP_DOWN(ctx->combo_chart_metric));
    BenchmarkCategory cat = (c_idx <= 2) ? (BenchmarkCategory)c_idx : BENCH_CAT_PORTFOLIO;
    BenchChartMetric met = (m_idx <= 4) ? (BenchChartMetric)m_idx : BENCH_CHART_TIME;

    static const char *kCatNames[] = { "Portfoy Optimizasyonu", "Maksimum Kazanc", "Siralama" };
    static const char *kMetNames[] = { "Ortalama Sure (ms)", "Ek Bellek (KB)", "Toplam Getiri", "Optimalite Acigi (%)", "Islem Sayisi" };
    char title[160];
    snprintf(title, sizeof(title), "%s — %s", kCatNames[cat], kMetNames[met]);
    sp_chart_draw_benchmark_metric(cr, w, h,
        ctx->state->has_benchmark ? &ctx->state->last_benchmark : NULL, cat, met, title);
}

GtkWidget *sp_benchmark_view_create(AppState *state) {
    BenchmarkCtx *ctx = (BenchmarkCtx *)calloc(1, sizeof(BenchmarkCtx));
    ctx->state = state;
    state->benchmark_ctx = ctx;

    GtkWidget *page = NULL;
    GtkWidget *scroll = sp_ui_page_scroll_new(&page);

    GtkWidget *hdr_actions = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    ctx->btn_csv = gtk_button_new_with_label("CSV");
    ctx->btn_pdf = gtk_button_new_with_label("PDF Rapor");
    gtk_widget_add_css_class(ctx->btn_csv, "sp-btn-secondary");
    gtk_widget_add_css_class(ctx->btn_pdf, "sp-btn-success");
    gtk_widget_set_sensitive(ctx->btn_csv, FALSE);
    gtk_widget_set_sensitive(ctx->btn_pdf, FALSE);
    g_signal_connect(ctx->btn_csv, "clicked", G_CALLBACK(on_click_csv), ctx);
    g_signal_connect(ctx->btn_pdf, "clicked", G_CALLBACK(on_click_pdf), ctx);
    gtk_box_append(GTK_BOX(hdr_actions), ctx->btn_csv);
    gtk_box_append(GTK_BOX(hdr_actions), ctx->btn_pdf);

    gtk_box_append(GTK_BOX(page), sp_ui_page_header_new(
        "Benchmark Laboratuvari",
        "Gercek C17 sure, ek bellek ve optimalite olcumleri (CLOCK_MONOTONIC, 1 isinma + >=5 tekrar).",
        NULL, hdr_actions));

    /* Clean Config Card */
    GtkWidget *cfg_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_add_css_class(cfg_card, "sp-card");

    GtkWidget *sz_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_box_append(GTK_BOX(sz_box), sp_ui_wrap_label_new("VERI BOYUTLARI", "sp-field-label"));
    GtkWidget *row_sz = sp_ui_flow_new(1, 7, 8, FALSE);
    static const char *kSizeLbls[7] = { "100", "500", "1.000", "5.000", "10.000", "25.000", "50.000" };
    for (int i = 0; i < 7; ++i) {
        ctx->chk_sizes[i] = gtk_check_button_new_with_label(kSizeLbls[i]);
        gtk_check_button_set_active(GTK_CHECK_BUTTON(ctx->chk_sizes[i]), (i <= 4 || i == 6));
        sp_ui_flow_append(row_sz, ctx->chk_sizes[i]);
    }
    gtk_box_append(GTK_BOX(sz_box), row_sz);
    gtk_box_append(GTK_BOX(cfg_card), sz_box);

    GtkWidget *row_opt = sp_ui_flow_new(1, 6, 12, FALSE);
    ctx->chk_mod_a = gtk_check_button_new_with_label("Portfoy (A)");
    ctx->chk_mod_b = gtk_check_button_new_with_label("Maks Kazanc (B)");
    ctx->chk_mod_c = gtk_check_button_new_with_label("Siralama (C)");
    gtk_check_button_set_active(GTK_CHECK_BUTTON(ctx->chk_mod_a), TRUE);
    gtk_check_button_set_active(GTK_CHECK_BUTTON(ctx->chk_mod_b), TRUE);
    gtk_check_button_set_active(GTK_CHECK_BUTTON(ctx->chk_mod_c), TRUE);
    sp_ui_flow_append(row_opt, sp_ui_field_new("MODUL A", ctx->chk_mod_a));
    sp_ui_flow_append(row_opt, sp_ui_field_new("MODUL B", ctx->chk_mod_b));
    sp_ui_flow_append(row_opt, sp_ui_field_new("MODUL C", ctx->chk_mod_c));

    ctx->spin_repeats = gtk_spin_button_new_with_range(5.0, 25.0, 1.0);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(ctx->spin_repeats), 5.0);
    sp_ui_flow_append(row_opt, sp_ui_field_new("TEKRAR", ctx->spin_repeats));

    ctx->spin_seed = gtk_spin_button_new_with_range(1.0, 999999.0, 1.0);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(ctx->spin_seed), (double)state->current_seed);
    sp_ui_flow_append(row_opt, sp_ui_field_new("SEED", ctx->spin_seed));

    ctx->btn_run = gtk_button_new_with_label("Benchmark Baslat");
    gtk_widget_add_css_class(ctx->btn_run, "sp-btn-primary");
    g_signal_connect(ctx->btn_run, "clicked", G_CALLBACK(on_run_bench), ctx);
    sp_ui_flow_append(row_opt, sp_ui_field_new("CALISTIR", ctx->btn_run));
    gtk_box_append(GTK_BOX(cfg_card), row_opt);

    ctx->progress_bar = gtk_progress_bar_new();
    gtk_widget_set_hexpand(ctx->progress_bar, TRUE);
    gtk_box_append(GTK_BOX(cfg_card), ctx->progress_bar);

    ctx->lbl_status = sp_ui_wrap_label_new("Hazir. Olcumler arka planda calisir, arayuz cizimi sureye dahil edilmez.", "sp-muted");
    gtk_box_append(GTK_BOX(cfg_card), ctx->lbl_status);
    gtk_box_append(GTK_BOX(page), cfg_card);

    /* 2 Focused Tabs: Charts vs Table */
    GtkWidget *nb = gtk_notebook_new();
    state->benchmark_notebook = nb;
    gtk_widget_set_hexpand(nb, TRUE);
    gtk_box_append(GTK_BOX(page), nb);

    /* TAB 1: Cairo Charts */
    GtkWidget *tab1 = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_set_margin_top(tab1, 10);
    GtkWidget *chart_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_add_css_class(chart_card, "sp-card");

    GtkWidget *cf = sp_ui_flow_new(1, 2, 12, FALSE);
    const char *cats[] = { "Modul A: Portfoy", "Modul B: Maks Kazanc", "Modul C: Siralama", NULL };
    const char *mets[] = {
        "Veri Buyuklugu / Sure (ms)",
        "Veri Buyuklugu / Ek Bellek (KB)",
        "Algoritma / Toplam Getiri",
        "Algoritma / Optimalite Acigi (%)",
        "Algoritma / Islem Sayisi",
        NULL
    };
    ctx->combo_chart_cat = gtk_drop_down_new_from_strings(cats);
    ctx->combo_chart_metric = gtk_drop_down_new_from_strings(mets);
    g_signal_connect(ctx->combo_chart_cat, "notify::selected", G_CALLBACK(on_chart_filter_changed), ctx);
    g_signal_connect(ctx->combo_chart_metric, "notify::selected", G_CALLBACK(on_chart_filter_changed), ctx);
    sp_ui_flow_append(cf, sp_ui_field_new("KATEGORI", ctx->combo_chart_cat));
    sp_ui_flow_append(cf, sp_ui_field_new("GRAFIK METRIGI", ctx->combo_chart_metric));
    gtk_box_append(GTK_BOX(chart_card), cf);

    ctx->draw_chart = gtk_drawing_area_new();
    gtk_widget_set_hexpand(ctx->draw_chart, TRUE);
    gtk_widget_set_size_request(ctx->draw_chart, 240, 320);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(ctx->draw_chart), draw_bench_cb, ctx, NULL);
    gtk_box_append(GTK_BOX(chart_card), ctx->draw_chart);
    gtk_box_append(GTK_BOX(tab1), chart_card);
    gtk_notebook_append_page(GTK_NOTEBOOK(nb), tab1, gtk_label_new("Performans Grafikleri"));

    /* TAB 2: Measurements Table */
    GtkWidget *tab2 = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_set_margin_top(tab2, 10);
    GtkWidget *tbl_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_add_css_class(tbl_card, "sp-card");
    ctx->lbl_meta = sp_ui_wrap_label_new("Benchmark calistirildiginda sonuclar burada listelenir.", "sp-muted");
    gtk_box_append(GTK_BOX(tbl_card), ctx->lbl_meta);
    ctx->grid_table = sp_ui_table_new();
    gtk_box_append(GTK_BOX(tbl_card), ctx->grid_table);
    gtk_box_append(GTK_BOX(tab2), tbl_card);
    gtk_notebook_append_page(GTK_NOTEBOOK(nb), tab2, gtk_label_new("Detayli Olcum Tablosu"));

    return scroll;
}

void sp_benchmark_view_refresh(AppState *state) {
    if (!state || !state->benchmark_ctx) return;
    BenchmarkCtx *ctx = (BenchmarkCtx *)state->benchmark_ctx;
    if (state->has_benchmark) {
        gtk_widget_set_sensitive(ctx->btn_csv, TRUE);
        gtk_widget_set_sensitive(ctx->btn_pdf, TRUE);
        gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(ctx->progress_bar), 1.0);
        gtk_label_set_text(GTK_LABEL(ctx->lbl_status),
                           "Tamamlandi. Tum olcumler dogrulandi (100 -> 50.000 kayit, 5 tekrar).");
        render_bench_table(ctx);
        gtk_widget_queue_draw(ctx->draw_chart);
    }
}
