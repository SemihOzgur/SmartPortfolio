#include "ui/views.h"
#include "algorithms/algo_catalog.h"
#include "ui/explain_dialog.h"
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
    GtkWidget *scroll = gtk_scrolled_window_new();
    GtkWidget *page = gtk_box_new(GTK_ORIENTATION_VERTICAL, 14);
    gtk_widget_add_css_class(page, "sp-page");
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroll), page);

    GtkWidget *title = gtk_label_new("Algoritma Rehberi & Akademik Sunum Modu");
    gtk_label_set_xalign(GTK_LABEL(title), 0.0f);
    gtk_widget_add_css_class(title, "sp-page-title");
    gtk_box_append(GTK_BOX(page), title);

    GtkWidget *sub = gtk_label_new(
        "Ders sunumu icin tum algoritmalarin tek ekranda teorik karsilastirma matrisi ve detayli 'Nasil Calisir?' kartlari.");
    gtk_label_set_xalign(GTK_LABEL(sub), 0.0f);
    gtk_widget_add_css_class(sub, "sp-page-subtitle");
    gtk_box_append(GTK_BOX(page), sub);

    /* Master Comparison Matrix Card */
    GtkWidget *mat_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_add_css_class(mat_card, "sp-card-accent");
    GtkWidget *mt = gtk_label_new("Tum Algoritmalarin Akademik Karsilastirma Matrisi");
    gtk_label_set_xalign(GTK_LABEL(mt), 0.0f);
    gtk_widget_add_css_class(mt, "sp-section-title");
    gtk_box_append(GTK_BOX(mat_card), mt);

    const char *matrix_txt =
        "Algoritma                        | Yaklasim                 | Zaman          | Ek Bellek        | Cozum Kalitesi\n"
        "----------------------------------------------------------------------------------------------------------------------------\n"
        "0/1 Knapsack (DP)                | Bottom-Up DP             | O(n * W)       | O(W + nW/8)      | Kesin Optimal (0/1)\n"
        "Fractional Knapsack (G/Maliyet)  | Greedy                   | O(n log n)     | O(n)             | Kesin Optimal (Kesirli)\n"
        "Risk-Duyarli Greedy (G/Risk)     | Greedy Sezgisel          | O(n log n)     | O(n)             | Risk-Ayarli Sezgisel\n"
        "0/1 Greedy Sezgiseli             | Greedy (0/1 kisitli)     | O(n log n)     | O(n)             | Sezgisel (Acik >= %0)\n"
        "Kadane Algoritmasi               | Lineer DP                | O(n)           | O(1)             | Kesin Optimal\n"
        "Divide & Conquer (Max Subarray)  | Bol ve Yonet             | O(n log n)     | O(log n) stack   | Kesin Optimal\n"
        "Merge Sort                       | Bol ve Yonet (Kararli)   | O(n log n)     | O(n)             | Kesin O(n log n), Stable\n"
        "Quick Sort (3-Way + Median3)     | Bol ve Yonet (Yerinde)   | Ort O(n log n) | O(log n) stack   | En Hizli In-Place, Unstable";

    GtkWidget *ml = gtk_label_new(matrix_txt);
    gtk_label_set_xalign(GTK_LABEL(ml), 0.0f);
    gtk_label_set_selectable(GTK_LABEL(ml), TRUE);
    gtk_widget_add_css_class(ml, "sp-mono");
    gtk_box_append(GTK_BOX(mat_card), ml);
    gtk_box_append(GTK_BOX(page), mat_card);

    /* Individual Presentation Cards for all 8 catalog entries */
    size_t n = sp_algo_catalog_count();
    for (size_t i = 0; i < n; ++i) {
        const AlgoGuideEntry *e = sp_algo_catalog_get((AlgoId)i);
        if (!e) continue;

        GtkWidget *card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
        gtk_widget_add_css_class(card, "sp-card");

        GtkWidget *hdr = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
        GtkWidget *name_lbl = gtk_label_new(e->name);
        gtk_label_set_xalign(GTK_LABEL(name_lbl), 0.0f);
        gtk_widget_set_hexpand(name_lbl, TRUE);
        gtk_widget_add_css_class(name_lbl, "sp-section-title");
        gtk_box_append(GTK_BOX(hdr), name_lbl);

        GtkWidget *tb = gtk_label_new(e->time_complexity);
        gtk_widget_add_css_class(tb, "sp-badge-blue");
        gtk_box_append(GTK_BOX(hdr), tb);

        GtkWidget *sb = gtk_label_new(e->space_complexity);
        gtk_widget_add_css_class(sb, "sp-badge-green");
        gtk_box_append(GTK_BOX(hdr), sb);

        GtkWidget *btn = gtk_button_new_with_label("Nasil Calisir? (Sunum)");
        gtk_widget_add_css_class(btn, "sp-btn-primary");
        GuideBtnData *bd = (GuideBtnData *)malloc(sizeof(GuideBtnData));
        bd->state = state;
        bd->algo_id = e->id;
        g_signal_connect_data(btn, "clicked", G_CALLBACK(on_open_algo_presentation), bd,
                              on_guide_btn_free, 0);
        gtk_box_append(GTK_BOX(hdr), btn);
        gtk_box_append(GTK_BOX(card), hdr);

        GtkWidget *desc = gtk_label_new(e->explanation);
        gtk_label_set_xalign(GTK_LABEL(desc), 0.0f);
        gtk_label_set_wrap(GTK_LABEL(desc), TRUE);
        gtk_widget_add_css_class(desc, "sp-muted");
        gtk_box_append(GTK_BOX(card), desc);

        gtk_box_append(GTK_BOX(page), card);
    }

    return scroll;
}
