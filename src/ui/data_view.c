#include "ui/views.h"
#include "data/csv_reader.h"
#include "data/generator.h"
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    AppState  *state;
    GtkWidget *combo_count;
    GtkWidget *spin_seed;
    GtkWidget *spin_days;
    GtkWidget *lbl_status;
    GtkWidget *lbl_preview;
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

    GtkWidget *scroll = gtk_scrolled_window_new();
    GtkWidget *page = gtk_box_new(GTK_ORIENTATION_VERTICAL, 14);
    gtk_widget_add_css_class(page, "sp-page");
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroll), page);

    GtkWidget *title = gtk_label_new("Veri Yonetimi — Sentetik Uretici & CSV Ice Aktarim");
    gtk_label_set_xalign(GTK_LABEL(title), 0.0f);
    gtk_widget_add_css_class(title, "sp-page-title");
    gtk_box_append(GTK_BOX(page), title);

    GtkWidget *sub = gtk_label_new(
        "Tekrarlanabilir seed tabanli sentetik finansal veri uretin veya dogrulamali CSV dosyalari yukleyin.");
    gtk_label_set_xalign(GTK_LABEL(sub), 0.0f);
    gtk_widget_add_css_class(sub, "sp-page-subtitle");
    gtk_box_append(GTK_BOX(page), sub);

    /* Synthetic Generator Card */
    GtkWidget *gen_card = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_widget_add_css_class(gen_card, "sp-card");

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

    gtk_box_append(GTK_BOX(gen_card), gtk_label_new("Varlik Sayisi:"));
    gtk_box_append(GTK_BOX(gen_card), ctx->combo_count);
    gtk_box_append(GTK_BOX(gen_card), gtk_label_new("Seed:"));
    gtk_box_append(GTK_BOX(gen_card), ctx->spin_seed);
    gtk_box_append(GTK_BOX(gen_card), gtk_label_new("Fiyat Gun Sayisi:"));
    gtk_box_append(GTK_BOX(gen_card), ctx->spin_days);
    gtk_box_append(GTK_BOX(gen_card), b_gen);
    gtk_box_append(GTK_BOX(page), gen_card);

    /* CSV Import Card */
    GtkWidget *csv_card = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_widget_add_css_class(csv_card, "sp-card");

    GtkWidget *b_samp = gtk_button_new_with_label("Ornek BIST/Kripto CSV Yukle");
    GtkWidget *b_ia   = gtk_button_new_with_label("Varlik CSV Ice Aktar...");
    GtkWidget *b_ip   = gtk_button_new_with_label("Fiyat Serisi CSV Ice Aktar...");
    gtk_widget_add_css_class(b_samp, "sp-btn-success");
    gtk_widget_add_css_class(b_ia, "sp-btn-secondary");
    gtk_widget_add_css_class(b_ip, "sp-btn-secondary");
    g_signal_connect(b_samp, "clicked", G_CALLBACK(on_load_sample_csv), ctx);
    g_signal_connect(b_ia, "clicked", G_CALLBACK(on_import_assets_csv), ctx);
    g_signal_connect(b_ip, "clicked", G_CALLBACK(on_import_prices_csv), ctx);

    gtk_box_append(GTK_BOX(csv_card), b_samp);
    gtk_box_append(GTK_BOX(csv_card), b_ia);
    gtk_box_append(GTK_BOX(csv_card), b_ip);
    gtk_box_append(GTK_BOX(page), csv_card);

    ctx->lbl_status = gtk_label_new("Desteklenen CSV alanlari: symbol, price, expected_return, risk, volume, date");
    gtk_label_set_xalign(GTK_LABEL(ctx->lbl_status), 0.0f);
    gtk_widget_add_css_class(ctx->lbl_status, "sp-muted");
    gtk_box_append(GTK_BOX(page), ctx->lbl_status);

    /* Preview Table Card */
    GtkWidget *prev_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_widget_add_css_class(prev_card, "sp-card");
    GtkWidget *pt = gtk_label_new("Aktif Veri Seti Onizleme (Ilk 25 Varlik)");
    gtk_label_set_xalign(GTK_LABEL(pt), 0.0f);
    gtk_widget_add_css_class(pt, "sp-section-title");
    gtk_box_append(GTK_BOX(prev_card), pt);

    ctx->lbl_preview = gtk_label_new("");
    gtk_label_set_xalign(GTK_LABEL(ctx->lbl_preview), 0.0f);
    gtk_label_set_selectable(GTK_LABEL(ctx->lbl_preview), TRUE);
    gtk_widget_add_css_class(ctx->lbl_preview, "sp-mono");
    gtk_box_append(GTK_BOX(prev_card), ctx->lbl_preview);
    gtk_box_append(GTK_BOX(page), prev_card);

    sp_data_view_refresh(state);
    return scroll;
}

void sp_data_view_refresh(AppState *state) {
    if (!state || !state->data_ctx) return;
    DataCtx *ctx = (DataCtx *)state->data_ctx;

    GString *gs = g_string_new("");
    g_string_append_printf(gs,
        "%-5s | %-9s | %-22s | %10s | %10s | %7s | %12s | %s\n"
        "---------------------------------------------------------------------------------------------------\n",
        "ID", "Sembol", "Varlik Adi", "Fiyat(TL)", "Getiri(TL)", "Risk", "Hacim", "MaxQty");

    size_t show = (state->assets.count > 25) ? 25 : state->assets.count;
    for (size_t i = 0; i < show; ++i) {
        const Asset *a = &state->assets.items[i];
        g_string_append_printf(gs,
            "%-5u | %-9s | %-22.22s | %10.1f | %10.1f | %7.1f | %12.0f | %u\n",
            a->id, a->symbol, a->name, a->price, a->expected_return, a->risk_score, a->volume, a->max_quantity);
    }
    if (state->assets.count > show) {
        g_string_append_printf(gs, "... (toplam %zu varlik)\n", state->assets.count);
    }

    gtk_label_set_text(GTK_LABEL(ctx->lbl_preview), gs->str);
    g_string_free(gs, TRUE);
}
