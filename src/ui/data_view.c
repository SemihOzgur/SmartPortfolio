#include "ui/views.h"
#include "data/csv_reader.h"
#include "data/generator.h"
#include "ui/responsive.h"
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    AppState  *state;
    GtkWidget *combo_count;
    GtkWidget *spin_seed;
    GtkWidget *spin_days;
    GtkWidget *lbl_status;
    GtkWidget *lbl_count_info;
    GtkWidget *grid_preview;
} DataCtx;

static void on_generate_synthetic(GtkButton *b, gpointer ud) {
    (void)b;
    DataCtx *ctx = (DataCtx *)ud;
    static const size_t kCounts[] = { 20, 100, 1000, 5000, 10000, 25000, 50000 };
    guint idx = gtk_drop_down_get_selected(GTK_DROP_DOWN(ctx->combo_count));
    size_t count = (idx < 7) ? kCounts[idx] : 100;
    uint64_t seed = (uint64_t)gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(ctx->spin_seed));
    size_t days = (size_t)gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(ctx->spin_days));

    ctx->state->current_seed = seed;

    AssetGenConfig acfg = sp_default_asset_gen_config(count, seed);
    PriceGenConfig pcfg = sp_default_price_gen_config(days, seed);

    SpStatus s1 = sp_generate_assets(&acfg, &ctx->state->assets);
    SpStatus s2 = sp_generate_price_series(&pcfg, &ctx->state->prices);
    if (s1 == SP_OK && s2 == SP_OK) {
        snprintf(ctx->state->asset_source_label, sizeof(ctx->state->asset_source_label),
                 "Sentetik (%zu varlik, seed=%llu)", count, (unsigned long long)seed);
        snprintf(ctx->state->price_source_label, sizeof(ctx->state->price_source_label),
                 "Sentetik (%s, %zu gun, seed=%llu)", ctx->state->prices.symbol, days, (unsigned long long)seed);
        gtk_label_set_text(GTK_LABEL(ctx->lbl_status),
                           "Sentetik varlik ve tarihsel fiyat verisi ayni seed ile tekrarlanabilir olarak uretildi.");
        sp_app_state_notify_data_changed(ctx->state);
    } else {
        gtk_label_set_text(GTK_LABEL(ctx->lbl_status), "Veri uretiminde hata olustu.");
    }
}

static void on_load_sample_csv(GtkButton *b, gpointer ud) {
    (void)b;
    DataCtx *ctx = (DataCtx *)ud;
    char apath[512], ppath[512];
    snprintf(apath, sizeof(apath), "%s/data/sample_assets.csv", SP_SOURCE_DIR);
    snprintf(ppath, sizeof(ppath), "%s/data/sample_prices.csv", SP_SOURCE_DIR);

    CsvImportReport r1, r2;
    SpStatus s1 = sp_csv_load_assets(apath, &ctx->state->assets, &r1);
    SpStatus s2 = sp_csv_load_price_series(ppath, NULL, &ctx->state->prices, &r2);

    if (s1 == SP_OK && s2 == SP_OK) {
        snprintf(ctx->state->asset_source_label, sizeof(ctx->state->asset_source_label),
                 "Ornek BIST/Kripto CSV (%zu varlik)", ctx->state->assets.count);
        snprintf(ctx->state->price_source_label, sizeof(ctx->state->price_source_label),
                 "Ornek Fiyat CSV (%s, %zu gun)", ctx->state->prices.symbol, ctx->state->prices.count);
        char msg[256];
        snprintf(msg, sizeof(msg),
                 "Ornek CSV verileri yuklendi: %zu varlik (%zu atlandi), %zu gunluk fiyat serisi.",
                 r1.rows_read, r1.rows_skipped, r2.rows_read);
        gtk_label_set_text(GTK_LABEL(ctx->lbl_status), msg);
        sp_app_state_notify_data_changed(ctx->state);
    } else {
        gtk_label_set_text(GTK_LABEL(ctx->lbl_status), "Ornek CSV dosyalari okunamadi.");
    }
}

static void on_open_assets_csv_done(GObject *src, GAsyncResult *res, gpointer ud) {
    DataCtx *ctx = (DataCtx *)ud;
    GFile *file = gtk_file_dialog_open_finish(GTK_FILE_DIALOG(src), res, NULL);
    if (!file) return;
    char *path = g_file_get_path(file);
    if (path) {
        CsvImportReport rep;
        SpStatus st = sp_csv_load_assets(path, &ctx->state->assets, &rep);
        char msg[384];
        if (st == SP_OK) {
            char *bname = g_path_get_basename(path);
            snprintf(ctx->state->asset_source_label, sizeof(ctx->state->asset_source_label),
                     "CSV: %s (%zu varlik)", bname, ctx->state->assets.count);
            g_free(bname);
            snprintf(msg, sizeof(msg), "Varlik CSV yuklendi: %zu gecerli satir, %zu hatali satir atlandi.",
                     rep.rows_read, rep.rows_skipped);
            sp_app_state_notify_data_changed(ctx->state);
        } else {
            snprintf(msg, sizeof(msg), "CSV dogrulama hatasi: %s", rep.last_error[0] ? rep.last_error : sp_status_string(st));
        }
        gtk_label_set_text(GTK_LABEL(ctx->lbl_status), msg);
        g_free(path);
    }
    g_object_unref(file);
}

static void on_open_prices_csv_done(GObject *src, GAsyncResult *res, gpointer ud) {
    DataCtx *ctx = (DataCtx *)ud;
    GFile *file = gtk_file_dialog_open_finish(GTK_FILE_DIALOG(src), res, NULL);
    if (!file) return;
    char *path = g_file_get_path(file);
    if (path) {
        CsvImportReport rep;
        SpStatus st = sp_csv_load_price_series(path, NULL, &ctx->state->prices, &rep);
        char msg[384];
        if (st == SP_OK) {
            snprintf(ctx->state->price_source_label, sizeof(ctx->state->price_source_label),
                     "CSV: %s (%zu gun)", ctx->state->prices.symbol, ctx->state->prices.count);
            snprintf(msg, sizeof(msg), "Fiyat serisi CSV yuklendi: %zu gun, %zu hatali satir atlandi.",
                     rep.rows_read, rep.rows_skipped);
            sp_app_state_notify_data_changed(ctx->state);
        } else {
            snprintf(msg, sizeof(msg), "Fiyat CSV hatasi: %s", rep.last_error[0] ? rep.last_error : sp_status_string(st));
        }
        gtk_label_set_text(GTK_LABEL(ctx->lbl_status), msg);
        g_free(path);
    }
    g_object_unref(file);
}

static void on_import_assets_csv(GtkButton *b, gpointer ud) {
    (void)b;
    DataCtx *ctx = (DataCtx *)ud;
    GtkFileDialog *dlg = gtk_file_dialog_new();
    gtk_file_dialog_set_title(dlg, "Varlik CSV Dosyasi Sec (symbol,price,expected_return,risk,volume,date)");
    gtk_file_dialog_open(dlg, ctx->state->window, NULL, on_open_assets_csv_done, ctx);
    g_object_unref(dlg);
}

static void on_import_prices_csv(GtkButton *b, gpointer ud) {
    (void)b;
    DataCtx *ctx = (DataCtx *)ud;
    GtkFileDialog *dlg = gtk_file_dialog_new();
    gtk_file_dialog_set_title(dlg, "Tarihsel Fiyat Serisi CSV Sec (date,price,symbol)");
    gtk_file_dialog_open(dlg, ctx->state->window, NULL, on_open_prices_csv_done, ctx);
    g_object_unref(dlg);
}

GtkWidget *sp_data_view_create(AppState *state) {
    DataCtx *ctx = (DataCtx *)calloc(1, sizeof(DataCtx));
    ctx->state = state;
    state->data_ctx = ctx;

    GtkWidget *page = NULL;
    GtkWidget *scroll = sp_ui_page_scroll_new(&page);

    gtk_box_append(GTK_BOX(page), sp_ui_wrap_label_new("Veri Yonetimi — Sentetik Uretici & CSV Ice Aktarim", "sp-page-title"));
    gtk_box_append(GTK_BOX(page), sp_ui_wrap_label_new(
        "Tekrarlanabilir seed tabanli sentetik finansal veri uretin veya dogrulamali CSV dosyalari yukleyin.",
        "sp-page-subtitle"));

    /* Synthetic Generator Card */
    GtkWidget *gen_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_add_css_class(gen_card, "sp-card");
    GtkWidget *gen_flow = sp_ui_flow_new(1, 4, 10, FALSE);

    const char *counts[] = { "20", "100", "1.000", "5.000", "10.000", "25.000", "50.000", NULL };
    ctx->combo_count = gtk_drop_down_new_from_strings(counts);
    gtk_drop_down_set_selected(GTK_DROP_DOWN(ctx->combo_count), 1);

    ctx->spin_seed = gtk_spin_button_new_with_range(1.0, 999999.0, 1.0);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(ctx->spin_seed), (double)state->current_seed);

    ctx->spin_days = gtk_spin_button_new_with_range(10.0, 5000.0, 10.0);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(ctx->spin_days), 60.0);

    GtkWidget *b_gen = gtk_button_new_with_label("Sentetik Veri Uret");
    gtk_widget_add_css_class(b_gen, "sp-btn-primary");
    g_signal_connect(b_gen, "clicked", G_CALLBACK(on_generate_synthetic), ctx);

    GtkWidget *g1 = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_box_append(GTK_BOX(g1), gtk_label_new("Varlik:")); gtk_box_append(GTK_BOX(g1), ctx->combo_count);
    sp_ui_flow_append(gen_flow, g1);

    GtkWidget *g2 = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_box_append(GTK_BOX(g2), gtk_label_new("Seed:")); gtk_box_append(GTK_BOX(g2), ctx->spin_seed);
    sp_ui_flow_append(gen_flow, g2);

    GtkWidget *g3 = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_box_append(GTK_BOX(g3), gtk_label_new("Gun:")); gtk_box_append(GTK_BOX(g3), ctx->spin_days);
    sp_ui_flow_append(gen_flow, g3);

    sp_ui_flow_append(gen_flow, b_gen);
    gtk_box_append(GTK_BOX(gen_card), gen_flow);
    gtk_box_append(GTK_BOX(page), gen_card);

    /* CSV Import Card */
    GtkWidget *csv_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_add_css_class(csv_card, "sp-card");
    GtkWidget *csv_flow = sp_ui_flow_new(1, 3, 10, FALSE);

    GtkWidget *b_samp = gtk_button_new_with_label("Ornek BIST/Kripto CSV Yukle");
    GtkWidget *b_ia   = gtk_button_new_with_label("Varlik CSV Ice Aktar...");
    GtkWidget *b_ip   = gtk_button_new_with_label("Fiyat Serisi CSV Ice Aktar...");
    gtk_widget_add_css_class(b_samp, "sp-btn-success");
    gtk_widget_add_css_class(b_ia, "sp-btn-secondary");
    gtk_widget_add_css_class(b_ip, "sp-btn-secondary");
    g_signal_connect(b_samp, "clicked", G_CALLBACK(on_load_sample_csv), ctx);
    g_signal_connect(b_ia, "clicked", G_CALLBACK(on_import_assets_csv), ctx);
    g_signal_connect(b_ip, "clicked", G_CALLBACK(on_import_prices_csv), ctx);
    sp_ui_flow_append(csv_flow, b_samp);
    sp_ui_flow_append(csv_flow, b_ia);
    sp_ui_flow_append(csv_flow, b_ip);
    gtk_box_append(GTK_BOX(csv_card), csv_flow);
    gtk_box_append(GTK_BOX(page), csv_card);

    ctx->lbl_status = sp_ui_wrap_label_new(
        "Desteklenen CSV alanlari: symbol, price, expected_return, risk, volume, date", "sp-muted");
    gtk_box_append(GTK_BOX(page), ctx->lbl_status);

    /* Responsive Preview Table Card */
    GtkWidget *prev_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_add_css_class(prev_card, "sp-card");
    gtk_box_append(GTK_BOX(prev_card), sp_ui_wrap_label_new("Aktif Veri Seti Onizleme (Ilk 25 Varlik)", "sp-section-title"));
    ctx->grid_preview = sp_ui_table_new();
    gtk_box_append(GTK_BOX(prev_card), ctx->grid_preview);
    ctx->lbl_count_info = sp_ui_wrap_label_new("", "sp-muted");
    gtk_box_append(GTK_BOX(prev_card), ctx->lbl_count_info);
    gtk_box_append(GTK_BOX(page), prev_card);

    sp_data_view_refresh(state);
    return scroll;
}

void sp_data_view_refresh(AppState *state) {
    if (!state || !state->data_ctx) return;
    DataCtx *ctx = (DataCtx *)state->data_ctx;

    sp_ui_table_clear(ctx->grid_preview);
    const char *hdrs[] = { "Sembol", "Varlik Adi", "Fiyat (TL)", "Getiri (TL)", "Risk", "Hacim", "MaxQty" };
    sp_ui_table_add_header(ctx->grid_preview, hdrs, 7);

    size_t show = (state->assets.count > 25) ? 25 : state->assets.count;
    for (size_t i = 0; i < show; ++i) {
        const Asset *a = &state->assets.items[i];
        char p_s[24], r_s[24], rk_s[16], v_s[24], q_s[16];
        snprintf(p_s, sizeof(p_s), "%.0f", a->price);
        snprintf(r_s, sizeof(r_s), "+%.1f", a->expected_return);
        snprintf(rk_s, sizeof(rk_s), "%.1f", a->risk_score);
        snprintf(v_s, sizeof(v_s), "%.0f", a->volume);
        snprintf(q_s, sizeof(q_s), "%u", a->max_quantity);
        const char *row[] = { a->symbol, a->name, p_s, r_s, rk_s, v_s, q_s };
        sp_ui_table_add_row(ctx->grid_preview, (int)(i + 1), row, 7, NULL);
    }

    char info[128];
    snprintf(info, sizeof(info), "Toplam %zu varlik ve %zu gunluk fiyat serisi bellekte aktif.",
             state->assets.count, state->prices.count);
    gtk_label_set_text(GTK_LABEL(ctx->lbl_count_info), info);
}
