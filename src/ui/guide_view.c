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

    gtk_box_append(GTK_BOX(page), sp_ui_page_header_new(
        "Algoritma Rehberi & Sunum Modu",
        "Ders sunumu icin tek ekranda karsilastirma matrisi ve detayli pseudocode kartlari.",
        NULL, NULL));

    GtkWidget *nb = gtk_notebook_new();
    gtk_widget_set_hexpand(nb, TRUE);
    gtk_box_append(GTK_BOX(page), nb);

    /* TAB 1: Clean Single-Screen Comparison Matrix */
    GtkWidget *tab1 = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_set_margin_top(tab1, 10);

    GtkWidget *mat_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_add_css_class(mat_card, "sp-card");
    gtk_box_append(GTK_BOX(mat_card), sp_ui_wrap_label_new("Teorik Karmasiklik & Optimalite Matrisi", "sp-section-title"));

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
    gtk_box_append(GTK_BOX(tab1), mat_card);
    gtk_notebook_append_page(GTK_NOTEBOOK(nb), tab1, gtk_label_new("Karsilastirma Matrisi"));

    /* TAB 2: Clean 2-Column Algorithm Presentation Cards */
    GtkWidget *tab2 = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_set_margin_top(tab2, 10);
    GtkWidget *cards_flow = sp_ui_flow_new(1, 2, 12, TRUE);

    for (size_t i = 0; i < n; ++i) {
        const AlgoGuideEntry *e = sp_algo_catalog_get((AlgoId)i);
        if (!e) continue;

        GtkWidget *card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
        gtk_widget_add_css_class(card, "sp-card");
        gtk_box_append(GTK_BOX(card), sp_ui_wrap_label_new(e->name, "sp-section-title"));

        GtkWidget *badges = sp_ui_flow_new(1, 2, 6, FALSE);
        GtkWidget *tb = gtk_label_new(e->time_complexity);
        gtk_widget_add_css_class(tb, "sp-badge-blue");
        GtkWidget *sb = gtk_label_new(e->space_complexity);
        gtk_widget_add_css_class(sb, "sp-badge-green");
        sp_ui_flow_append(badges, tb);
        sp_ui_flow_append(badges, sb);
        gtk_box_append(GTK_BOX(card), badges);

        gtk_box_append(GTK_BOX(card), sp_ui_wrap_label_new(e->explanation, "sp-muted"));

        GtkWidget *btn = gtk_button_new_with_label("Sunum Penceresini Ac");
        gtk_widget_add_css_class(btn, "sp-btn-primary");
        GuideBtnData *bd = (GuideBtnData *)malloc(sizeof(GuideBtnData));
        bd->state = state;
        bd->algo_id = e->id;
        g_signal_connect_data(btn, "clicked", G_CALLBACK(on_open_algo_presentation), bd,
                              on_guide_btn_free, 0);
        gtk_box_append(GTK_BOX(card), btn);

        sp_ui_flow_append(cards_flow, card);
    }
    gtk_box_append(GTK_BOX(tab2), cards_flow);
    gtk_notebook_append_page(GTK_NOTEBOOK(nb), tab2, gtk_label_new("Algoritma Kartlari & Pseudocode"));

    return scroll;
}
