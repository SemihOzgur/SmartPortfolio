#include "ui/views.h"
#include "algorithms/algo_catalog.h"
#include "ui/explain_dialog.h"
#include "ui/responsive.h"
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    AppState *state;
    AlgoId    algo_id;
} GuideBtnData;

static void on_guide_btn_free(gpointer data, GClosure *closure) {
    (void)closure;
    free(data);
}

static void on_open_algo_presentation(GtkButton *b, gpointer ud) {
    (void)b;
    GuideBtnData *d = (GuideBtnData *)ud;
    sp_show_explain_dialog(d->state->window, d->algo_id, NULL, NULL);
}

GtkWidget *sp_guide_view_create(AppState *state) {
    GtkWidget *page = NULL;
    GtkWidget *scroll = sp_ui_page_scroll_new(&page);

    gtk_box_append(GTK_BOX(page), sp_ui_wrap_label_new("Algoritma Rehberi & Akademik Sunum Modu", "sp-page-title"));
    gtk_box_append(GTK_BOX(page), sp_ui_wrap_label_new(
        "Ders sunumu icin tum algoritmalarin tek ekranda teorik karsilastirma matrisi ve detayli 'Nasil Calisir?' kartlari.",
        "sp-page-subtitle"));

    /* Responsive Master Comparison Matrix Grid */
    GtkWidget *mat_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_add_css_class(mat_card, "sp-card-accent");
    gtk_box_append(GTK_BOX(mat_card), sp_ui_wrap_label_new("Tum Algoritmalarin Akademik Karsilastirma Matrisi", "sp-section-title"));

    GtkWidget *grid = sp_ui_table_new();
    const char *hdrs[] = { "Algoritma", "Yaklasim", "Zaman", "Ek Bellek", "Cozum Kalitesi" };
    sp_ui_table_add_header(grid, hdrs, 5);

    size_t n = sp_algo_catalog_count();
    for (size_t i = 0; i < n; ++i) {
        const AlgoGuideEntry *e = sp_algo_catalog_get((AlgoId)i);
        if (!e) continue;
        const char *row[] = { e->name, e->paradigm, e->time_complexity, e->space_complexity, e->optimality };
        sp_ui_table_add_row(grid, (int)(i + 1), row, 5, NULL);
    }
    gtk_box_append(GTK_BOX(mat_card), grid);
    gtk_box_append(GTK_BOX(page), mat_card);

    /* Individual Presentation Cards */
    for (size_t i = 0; i < n; ++i) {
        const AlgoGuideEntry *e = sp_algo_catalog_get((AlgoId)i);
        if (!e) continue;

        GtkWidget *card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
        gtk_widget_add_css_class(card, "sp-card");

        GtkWidget *hdr_flow = sp_ui_flow_new(1, 4, 8, FALSE);
        GtkWidget *name_lbl = sp_ui_wrap_label_new(e->name, "sp-section-title");
        GtkWidget *tb = gtk_label_new(e->time_complexity);
        gtk_widget_add_css_class(tb, "sp-badge-blue");
        GtkWidget *sb = gtk_label_new(e->space_complexity);
        gtk_widget_add_css_class(sb, "sp-badge-green");

        GtkWidget *btn = gtk_button_new_with_label("Nasil Calisir? (Sunum)");
        gtk_widget_add_css_class(btn, "sp-btn-primary");
        GuideBtnData *bd = (GuideBtnData *)malloc(sizeof(GuideBtnData));
        bd->state = state;
        bd->algo_id = e->id;
        g_signal_connect_data(btn, "clicked", G_CALLBACK(on_open_algo_presentation), bd,
                              on_guide_btn_free, 0);

        sp_ui_flow_append(hdr_flow, name_lbl);
        sp_ui_flow_append(hdr_flow, tb);
        sp_ui_flow_append(hdr_flow, sb);
        sp_ui_flow_append(hdr_flow, btn);
        gtk_box_append(GTK_BOX(card), hdr_flow);

        gtk_box_append(GTK_BOX(card), sp_ui_wrap_label_new(e->explanation, "sp-muted"));
        gtk_box_append(GTK_BOX(page), card);
    }

    return scroll;
}
